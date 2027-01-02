/*******************************************************************************
* djinterp [desc]                                                      db_desc.c
*
*   desc's describers of db's common types: a column to create, a column of a
* table, a column list and a name list; what a call waits for; and a query's
* value, field and rows. For each, its units and its field list, and for the
* lists and the rows the contents a level down; and the layout rows as this
* library was built. A describer reads fields only, so this unit calls none
* of db's functions.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/desc/of/db_desc.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "../../../../../inc/djinterp/c/desc/of/db_desc.h"  // corresponding header
// std
#include <stddef.h>  // NULL, size_t
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // int64_t, uint32_t

#if D_INTERNAL_DESC_OF_DB


//==============================================================================
// 1.  COMMON
//==============================================================================

// D_DB_DESC_TYPE_COUNT
//   constant: the column types db names, D_DB_TYPE_NONE to D_DB_TYPE_UUID;
// a type past them reads as unknown.
#define D_DB_DESC_TYPE_COUNT  15u

// D_DB_DESC_TYPE_BIT
//   macro: a column type's plan bit, 1 << type, which the column's plan sets
// for its noun; an unknown type takes NONE's.
// A macro, so that it is a constant expression the units can use.
#define D_DB_DESC_TYPE_BIT(type_) (1u << (type_))

// the column types' words, as d_db_type_name gives them, enum dj_db_type's
// order
static const char* const dj_internal_db_desc_type_keys[] =
{
    "none", "boolean", "integer", "big_integer", "floating_point",
    "decimal", "string", "binary", "date", "time", "datetime", "timestamp",
    "json", "xml", "uuid"
};

// the column types' words in prose, the same order
static const char* const dj_internal_db_desc_type_words[] =
{
    "untyped", "boolean", "integer", "big integer", "floating-point",
    "decimal", "string", "binary", "date", "time", "datetime", "timestamp",
    "JSON", "XML", "UUID"
};

/**
 * @brief A column type db names, or NONE for one it does not.
 *
 * @param[in] _type  the type.
 * @return the type; D_DB_TYPE_NONE past the last db names.
 */
static
unsigned
d_internal_db_desc_type(
    enum dj_db_type _type
)
{
    return ((unsigned)_type < D_DB_DESC_TYPE_COUNT) ? (unsigned)_type
                                                    : 0u;
}

/**
 * @brief A column type's key, as d_db_type_name gives it.
 *
 * @param[in] _type  the type.
 * @return the key; "unknown" for a type db does not name.
 */
static
struct dj_ostream_value
d_internal_db_desc_type_key(
    enum dj_db_type _type
)
{
    return ((unsigned)_type < D_DB_DESC_TYPE_COUNT)
               ? d_ostream_value_text(
                     dj_internal_db_desc_type_keys[(unsigned)_type])
               : d_ostream_value_text("unknown");
}

/**
 * @brief A string a describer reads, none where it is null or empty.
 *
 * @param[in] _text  the string.
 * @return the text; none for a null or an empty string.
 */
static
struct dj_ostream_value
d_internal_db_desc_text(
    const char* _text
)
{
    return ( (_text != NULL) &&
             (_text[0] != '\0') ) ? d_ostream_value_text(_text)
                                  : d_ostream_value_none();
}

/**
 * @brief Whether a string a describer reads has text.
 *
 * @param[in] _text  the string.
 * @return true when it is neither null nor empty.
 */
static
bool
d_internal_db_desc_has(
    const char* _text
)
{
    return ( (_text != NULL) &&
             (_text[0] != '\0') );
}


//==============================================================================
// 2.  A COLUMN TO CREATE
//==============================================================================

// D_DB_DESC_COLUMN_NAME
//   constant: a column's name, field 0 of its field list.
#define D_DB_DESC_COLUMN_NAME  0u

// D_DB_DESC_COLUMN_TYPE
//   constant: a column's type, field 1 of its field list.
#define D_DB_DESC_COLUMN_TYPE  1u

// D_DB_DESC_COLUMN_FLAGS
//   constant: a column's flags, field 2 of its field list.
#define D_DB_DESC_COLUMN_FLAGS  2u

// D_DB_DESC_COLUMN_KEY
//   constant: whether a column is in the primary key, field 3.
#define D_DB_DESC_COLUMN_KEY  3u

// D_DB_DESC_COLUMN_AUTO
//   constant: whether a column auto-increments, field 4.
#define D_DB_DESC_COLUMN_AUTO  4u

// D_DB_DESC_COLUMN_NOT_NULL
//   constant: whether a column refuses NULL, field 5.
#define D_DB_DESC_COLUMN_NOT_NULL  5u

// D_DB_DESC_COLUMN_UNIQUE
//   constant: whether a column's values are unique, field 6.
#define D_DB_DESC_COLUMN_UNIQUE  6u

// D_DB_DESC_COLUMN_DEFAULT
//   constant: a column's DEFAULT expression, field 7.
#define D_DB_DESC_COLUMN_DEFAULT  7u

// D_DB_DESC_COLUMN_SIZE
//   constant: a column's length or precision, field 8.
#define D_DB_DESC_COLUMN_SIZE  8u

// D_DB_DESC_COLUMN_SCALE
//   constant: a column's decimal scale, field 9.
#define D_DB_DESC_COLUMN_SCALE  9u

// D_DB_DESC_COLUMN_TYPE_SQL
//   constant: a column's vendor type, field 10.
#define D_DB_DESC_COLUMN_TYPE_SQL  10u

// D_DB_DESC_COLUMN_KEY_PLACE
//   constant: a column's place in the primary key, field 11.
#define D_DB_DESC_COLUMN_KEY_PLACE  11u

// D_DB_DESC_COLUMN_IF_NAMED
//   constant: a column's plan bit for a name, at the line; above the types'
// bits.
#define D_DB_DESC_COLUMN_IF_NAMED  (1u << 16)

// D_DB_DESC_COLUMN_IF_NOT_NULL
//   constant: a column's plan bit for NOT NULL, at the line.
#define D_DB_DESC_COLUMN_IF_NOT_NULL  (1u << 17)

// D_DB_DESC_COLUMN_IF_UNIQUE
//   constant: a column's plan bit for UNIQUE, at the line.
#define D_DB_DESC_COLUMN_IF_UNIQUE  (1u << 18)

// D_DB_DESC_COLUMN_IF_KEY
//   constant: a column's plan bit for the primary key without a place, at
// the sentence.
#define D_DB_DESC_COLUMN_IF_KEY  (1u << 19)

// D_DB_DESC_COLUMN_IF_KEY_PLACE
//   constant: a column's plan bit for its place in the primary key, at the
// sentence.
#define D_DB_DESC_COLUMN_IF_KEY_PLACE  (1u << 20)

// D_DB_DESC_COLUMN_IF_AUTO
//   constant: a column's plan bit for AUTO_INCREMENT, at the sentence.
#define D_DB_DESC_COLUMN_IF_AUTO  (1u << 21)

// D_DB_DESC_COLUMN_IF_DEFAULT
//   constant: a column's plan bit for a DEFAULT, at the sentence.
#define D_DB_DESC_COLUMN_IF_DEFAULT  (1u << 22)

// D_DB_DESC_COLUMN_IF_TYPE_SQL
//   constant: a column's plan bit for a vendor type, at the sentence.
#define D_DB_DESC_COLUMN_IF_TYPE_SQL  (1u << 23)

// D_DB_DESC_COLUMN_IF_LENGTH
//   constant: a column's plan bit for a length, in detail.
#define D_DB_DESC_COLUMN_IF_LENGTH  (1u << 24)

// D_DB_DESC_COLUMN_IF_PRECISION
//   constant: a column's plan bit for a decimal's precision and scale, in
// detail.
#define D_DB_DESC_COLUMN_IF_PRECISION  (1u << 25)

/**
 * @brief A column's plan: its type at every ring, for the noun, unless a
 *        vendor type stands in for it; its name and constraints at the line;
 *        its key, its default and its vendor type at the sentence; its size
 *        in detail.
 *
 * @param[in] _object  the column described, a struct dj_db_column.
 * @param[in] _ring    the ring in force.
 * @return the plan's bits: the units that apply at the ring, and the type's.
 */
static
uint32_t
d_internal_db_desc_column_plan(
    const void* _object,
    uint32_t    _ring
)
{
    const struct dj_db_column* column = (const struct dj_db_column*)_object;
    const bool                 vendor =
        d_internal_db_desc_has(column->type_sql);
    const unsigned             type   = vendor
                                            ? 0u
                                            : d_internal_db_desc_type(
                                                  column->type);
    uint32_t                   bits   = D_DB_DESC_TYPE_BIT(type);

    // at the line: its name and its constraints
    if (_ring >= D_DESC_RING_LINE)
    {
        bits |= d_internal_db_desc_has(column->name)
                    ? D_DB_DESC_COLUMN_IF_NAMED
                    : 0u;
        bits |= ((column->flags & D_DB_COLUMN_NOT_NULL) != 0u)
                    ? D_DB_DESC_COLUMN_IF_NOT_NULL
                    : 0u;
        bits |= ((column->flags & D_DB_COLUMN_UNIQUE) != 0u)
                    ? D_DB_DESC_COLUMN_IF_UNIQUE
                    : 0u;
    }

    // at the sentence: its key, its default, its vendor type
    if (_ring >= D_DESC_RING_SENTENCE)
    {
        if ((column->flags & D_DB_COLUMN_PRIMARY_KEY) != 0u)
        {
            bits |= (column->key_place != 0u) ? D_DB_DESC_COLUMN_IF_KEY_PLACE
                                              : D_DB_DESC_COLUMN_IF_KEY;
        }

        bits |= ((column->flags & D_DB_COLUMN_AUTO_INCREMENT) != 0u)
                    ? D_DB_DESC_COLUMN_IF_AUTO
                    : 0u;
        bits |= d_internal_db_desc_has(column->default_sql)
                    ? D_DB_DESC_COLUMN_IF_DEFAULT
                    : 0u;
        bits |= vendor ? D_DB_DESC_COLUMN_IF_TYPE_SQL : 0u;
    }

    // in detail: a decimal's precision and scale, or a length
    if ( (_ring >= D_DESC_RING_DETAILED)  &&
         (column->size != 0u)             &&
         (!vendor) )
    {
        bits |= (column->type == D_DB_TYPE_DECIMAL)
                    ? D_DB_DESC_COLUMN_IF_PRECISION
                    : D_DB_DESC_COLUMN_IF_LENGTH;
    }

    return bits;
}

/**
 * @brief Reads one of a column's fields; a string db left null or empty is
 *        none, as are a size, a scale and a place of 0, which mean none.
 *
 * @param[in] _object  the column described, a struct dj_db_column.
 * @param[in] _field   the field's index in the field list.
 * @return the field's value; none for a field the record does not have.
 */
static
struct dj_ostream_value
d_internal_db_desc_column_read(
    const void* _object,
    uint32_t    _field
)
{
    const struct dj_db_column* column = (const struct dj_db_column*)_object;
    const unsigned             flags  = column->flags;

    // the field, by its number
    switch (_field)
    {
        case D_DB_DESC_COLUMN_NAME:
            return d_internal_db_desc_text(column->name);
        case D_DB_DESC_COLUMN_TYPE:
            return d_internal_db_desc_type_key(column->type);
        case D_DB_DESC_COLUMN_FLAGS:
            return d_ostream_value_ulong((unsigned long)flags);
        case D_DB_DESC_COLUMN_KEY:
            return d_ostream_value_bool(
                       ((flags & D_DB_COLUMN_PRIMARY_KEY) != 0u) ? 1 : 0);
        case D_DB_DESC_COLUMN_AUTO:
            return d_ostream_value_bool(
                       ((flags & D_DB_COLUMN_AUTO_INCREMENT) != 0u) ? 1 : 0);
        case D_DB_DESC_COLUMN_NOT_NULL:
            return d_ostream_value_bool(
                       ((flags & D_DB_COLUMN_NOT_NULL) != 0u) ? 1 : 0);
        case D_DB_DESC_COLUMN_UNIQUE:
            return d_ostream_value_bool(
                       ((flags & D_DB_COLUMN_UNIQUE) != 0u) ? 1 : 0);
        case D_DB_DESC_COLUMN_DEFAULT:
            return d_internal_db_desc_text(column->default_sql);
        case D_DB_DESC_COLUMN_SIZE:
            return (column->size != 0u)
                       ? d_ostream_value_ulong((unsigned long)column->size)
                       : d_ostream_value_none();
        case D_DB_DESC_COLUMN_SCALE:
            return (column->type == D_DB_TYPE_DECIMAL)
                       ? d_ostream_value_ulong((unsigned long)column->scale)
                       : d_ostream_value_none();
        case D_DB_DESC_COLUMN_TYPE_SQL:
            return d_internal_db_desc_text(column->type_sql);
        case D_DB_DESC_COLUMN_KEY_PLACE:
            return (column->key_place != 0u)
                       ? d_ostream_value_ulong((unsigned long)column->key_place)
                       : d_ostream_value_none();
        default:
            return d_ostream_value_none();
    }
}

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_UNITS) )
// the nouns, one a type
static const struct dj_desc_op dj_internal_db_desc_ops_column[] =
    { D_DESC_T("column"), D_DESC_END };
static const struct dj_desc_op dj_internal_db_desc_ops_boolean[] =
    { D_DESC_T("boolean column"), D_DESC_END };
static const struct dj_desc_op dj_internal_db_desc_ops_integer[] =
    { D_DESC_T("integer column"), D_DESC_END };
static const struct dj_desc_op dj_internal_db_desc_ops_big_integer[] =
    { D_DESC_T("big integer column"), D_DESC_END };
static const struct dj_desc_op dj_internal_db_desc_ops_floating[] =
    { D_DESC_T("floating-point column"), D_DESC_END };
static const struct dj_desc_op dj_internal_db_desc_ops_decimal[] =
    { D_DESC_T("decimal column"), D_DESC_END };
static const struct dj_desc_op dj_internal_db_desc_ops_string[] =
    { D_DESC_T("string column"), D_DESC_END };
static const struct dj_desc_op dj_internal_db_desc_ops_binary[] =
    { D_DESC_T("binary column"), D_DESC_END };
static const struct dj_desc_op dj_internal_db_desc_ops_date[] =
    { D_DESC_T("date column"), D_DESC_END };
static const struct dj_desc_op dj_internal_db_desc_ops_time[] =
    { D_DESC_T("time column"), D_DESC_END };
static const struct dj_desc_op dj_internal_db_desc_ops_datetime[] =
    { D_DESC_T("datetime column"), D_DESC_END };
static const struct dj_desc_op dj_internal_db_desc_ops_timestamp[] =
    { D_DESC_T("timestamp column"), D_DESC_END };
static const struct dj_desc_op dj_internal_db_desc_ops_json[] =
    { D_DESC_T("JSON column"), D_DESC_END };
static const struct dj_desc_op dj_internal_db_desc_ops_xml[] =
    { D_DESC_T("XML column"), D_DESC_END };
static const struct dj_desc_op dj_internal_db_desc_ops_uuid[] =
    { D_DESC_T("UUID column"), D_DESC_END };
#if D_DESC_BUILT(LINE, POLICY)
static const struct dj_desc_op dj_internal_db_desc_ops_not_null[] =
    { D_DESC_T("not-null"), D_DESC_END };
static const struct dj_desc_op dj_internal_db_desc_ops_unique[] =
    { D_DESC_T("unique"), D_DESC_END };
#endif
#if D_DESC_BUILT(LINE, IDENTITY)
static const struct dj_desc_op dj_internal_db_desc_ops_column_named[] =
    { D_DESC_T("named "), D_DESC_F(D_DB_DESC_COLUMN_NAME), D_DESC_END };
#endif
#if D_DESC_BUILT(SENTENCE, POLICY)
static const struct dj_desc_op dj_internal_db_desc_ops_key[] =
    { D_DESC_T("It is in the primary key."), D_DESC_END };
static const struct dj_desc_op dj_internal_db_desc_ops_key_place[] =
    { D_DESC_T("It is place "), D_DESC_F(D_DB_DESC_COLUMN_KEY_PLACE),
      D_DESC_T(" of the primary key."), D_DESC_END };
static const struct dj_desc_op dj_internal_db_desc_ops_auto[] =
    { D_DESC_T("It auto-increments."), D_DESC_END };
static const struct dj_desc_op dj_internal_db_desc_ops_default[] =
    { D_DESC_T("Its default is "), D_DESC_F(D_DB_DESC_COLUMN_DEFAULT),
      D_DESC_T("."), D_DESC_END };
#endif
#if D_DESC_BUILT(SENTENCE, TYPE)
static const struct dj_desc_op dj_internal_db_desc_ops_type_sql[] =
    { D_DESC_T("Its type is written "), D_DESC_F(D_DB_DESC_COLUMN_TYPE_SQL),
      D_DESC_T("."), D_DESC_END };
#endif
#if D_DESC_BUILT(DETAILED, TYPE)
static const struct dj_desc_op dj_internal_db_desc_ops_length[] =
    { D_DESC_T("Its length is at most "), D_DESC_F(D_DB_DESC_COLUMN_SIZE),
      D_DESC_T("."), D_DESC_END };
static const struct dj_desc_op dj_internal_db_desc_ops_precision[] =
    { D_DESC_T("Its precision is "), D_DESC_F(D_DB_DESC_COLUMN_SIZE),
      D_DESC_T(" and its scale "), D_DESC_F(D_DB_DESC_COLUMN_SCALE),
      D_DESC_T("."), D_DESC_END };
#endif

// D_DB_DESC_NOUN
//   macro: the noun unit of a column type.
// A macro, so that it can stand in a static table's initialiser.
#define D_DB_DESC_NOUN(type_, ops_)                                            \
    D_DESC_UNIT(D_DESC_RING_NAME,                                              \
                D_DESC_LAYER_TYPE,                                             \
                D_DESC_SLOT_NOUN,                                              \
                D_DB_DESC_TYPE_BIT(type_),                                     \
                0u,                                                            \
                (ops_))

static const struct dj_desc_unit dj_internal_db_desc_column_units[] =
{
#if D_DESC_BUILT(LINE, POLICY)
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_CONDITION,
                D_DB_DESC_COLUMN_IF_NOT_NULL,
                0u,
                dj_internal_db_desc_ops_not_null),
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_QUALITY,
                D_DB_DESC_COLUMN_IF_UNIQUE,
                0u,
                dj_internal_db_desc_ops_unique),
#endif
    D_DB_DESC_NOUN(D_DB_TYPE_NONE,           dj_internal_db_desc_ops_column),
    D_DB_DESC_NOUN(D_DB_TYPE_BOOLEAN,        dj_internal_db_desc_ops_boolean),
    D_DB_DESC_NOUN(D_DB_TYPE_INTEGER,        dj_internal_db_desc_ops_integer),
    D_DB_DESC_NOUN(D_DB_TYPE_BIG_INTEGER,
                   dj_internal_db_desc_ops_big_integer),
    D_DB_DESC_NOUN(D_DB_TYPE_FLOATING_POINT, dj_internal_db_desc_ops_floating),
    D_DB_DESC_NOUN(D_DB_TYPE_DECIMAL,        dj_internal_db_desc_ops_decimal),
    D_DB_DESC_NOUN(D_DB_TYPE_STRING,         dj_internal_db_desc_ops_string),
    D_DB_DESC_NOUN(D_DB_TYPE_BINARY,         dj_internal_db_desc_ops_binary),
    D_DB_DESC_NOUN(D_DB_TYPE_DATE,           dj_internal_db_desc_ops_date),
    D_DB_DESC_NOUN(D_DB_TYPE_TIME,           dj_internal_db_desc_ops_time),
    D_DB_DESC_NOUN(D_DB_TYPE_DATETIME,       dj_internal_db_desc_ops_datetime),
    D_DB_DESC_NOUN(D_DB_TYPE_TIMESTAMP,      dj_internal_db_desc_ops_timestamp),
    D_DB_DESC_NOUN(D_DB_TYPE_JSON,           dj_internal_db_desc_ops_json),
    D_DB_DESC_NOUN(D_DB_TYPE_XML,            dj_internal_db_desc_ops_xml),
    D_DB_DESC_NOUN(D_DB_TYPE_UUID,           dj_internal_db_desc_ops_uuid),
#if D_DESC_BUILT(LINE, IDENTITY)
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_IDENTITY,
                D_DESC_SLOT_COMPLEMENT,
                D_DB_DESC_COLUMN_IF_NAMED,
                0u,
                dj_internal_db_desc_ops_column_named),
#endif
#if D_DESC_BUILT(SENTENCE, POLICY)
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_REMARK,
                D_DB_DESC_COLUMN_IF_KEY,
                0u,
                dj_internal_db_desc_ops_key),
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_REMARK,
                D_DB_DESC_COLUMN_IF_KEY_PLACE,
                0u,
                dj_internal_db_desc_ops_key_place),
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_REMARK,
                D_DB_DESC_COLUMN_IF_AUTO,
                0u,
                dj_internal_db_desc_ops_auto),
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_REMARK,
                D_DB_DESC_COLUMN_IF_DEFAULT,
                0u,
                dj_internal_db_desc_ops_default),
#endif
#if D_DESC_BUILT(SENTENCE, TYPE)
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_TYPE,
                D_DESC_SLOT_REMARK,
                D_DB_DESC_COLUMN_IF_TYPE_SQL,
                0u,
                dj_internal_db_desc_ops_type_sql),
#endif
#if D_DESC_BUILT(DETAILED, TYPE)
    D_DESC_UNIT(D_DESC_RING_DETAILED,
                D_DESC_LAYER_TYPE,
                D_DESC_SLOT_REMARK,
                D_DB_DESC_COLUMN_IF_LENGTH,
                0u,
                dj_internal_db_desc_ops_length),
    D_DESC_UNIT(D_DESC_RING_DETAILED,
                D_DESC_LAYER_TYPE,
                D_DESC_SLOT_REMARK,
                D_DB_DESC_COLUMN_IF_PRECISION,
                0u,
                dj_internal_db_desc_ops_precision),
#endif
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_UNITS

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_FACTS) )
// D_DB_DESC_SEEN
//   macro: a field list's row of a record's state now.
// A macro, so that it can stand in a static table's initialiser.
#define D_DB_DESC_SEEN(key_, label_, layer_, importance_)                      \
    D_DESC_FIELD((key_),                                                       \
                 (label_),                                                     \
                 (layer_),                                                     \
                 (importance_),                                                \
                 D_DESC_TRUTH_OBSERVED)

static const struct dj_desc_field dj_internal_db_desc_column_fields[] =
{
    D_DB_DESC_SEEN("name", "name", D_DESC_LAYER_IDENTITY, 0u),
    D_DB_DESC_SEEN("data_type", "data type", D_DESC_LAYER_TYPE, 0u),
    D_DB_DESC_SEEN("flags", "flags", D_DESC_LAYER_POLICY, 3u),
    D_DB_DESC_SEEN("primary_key", "in the primary key", D_DESC_LAYER_POLICY,
                   1u),
    D_DB_DESC_SEEN("auto_increment", "auto-increments", D_DESC_LAYER_POLICY,
                   1u),
    D_DB_DESC_SEEN("not_null", "not null", D_DESC_LAYER_POLICY, 1u),
    D_DB_DESC_SEEN("unique", "unique", D_DESC_LAYER_POLICY, 1u),
    D_DB_DESC_SEEN("default", "default", D_DESC_LAYER_POLICY, 1u),
    D_DB_DESC_SEEN("size", "size", D_DESC_LAYER_TYPE, 2u),
    D_DB_DESC_SEEN("scale", "scale", D_DESC_LAYER_TYPE, 2u),
    D_DB_DESC_SEEN("type_sql", "vendor type", D_DESC_LAYER_TYPE, 1u),
    D_DB_DESC_SEEN("key_place", "place in the primary key",
                   D_DESC_LAYER_POLICY, 2u)
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_FACTS

const struct dj_desc_type dj_desc_type_dj_db_column =
{
    "db_column",
    "column definition",
    D_DESC_UNITS_TABLE(dj_internal_db_desc_column_units),
    D_DESC_FIELDS_TABLE(dj_internal_db_desc_column_fields),
    d_internal_db_desc_column_plan,
    d_internal_db_desc_column_read,
    NULL
};


//==============================================================================
// 3.  A COLUMN OF A TABLE
//==============================================================================

// D_DB_DESC_INFO_NAME
//   constant: a table column's name, field 0 of its field list.
#define D_DB_DESC_INFO_NAME  0u

// D_DB_DESC_INFO_TYPE
//   constant: a table column's declared type, field 1.
#define D_DB_DESC_INFO_TYPE  1u

// D_DB_DESC_INFO_DEFAULT
//   constant: a table column's DEFAULT expression, field 2.
#define D_DB_DESC_INFO_DEFAULT  2u

// D_DB_DESC_INFO_KEY
//   constant: a table column's place in the primary key, field 3.
#define D_DB_DESC_INFO_KEY  3u

// D_DB_DESC_INFO_NOT_NULL
//   constant: whether a table column refuses NULL, field 4.
#define D_DB_DESC_INFO_NOT_NULL  4u

// D_DB_DESC_INFO_GENERATED
//   constant: whether the database computes a table column, field 5.
#define D_DB_DESC_INFO_GENERATED  5u

// D_DB_DESC_INFO_IF_NAMED
//   constant: a table column's plan bit for a name, at the line.
#define D_DB_DESC_INFO_IF_NAMED  (1u << 0)

// D_DB_DESC_INFO_IF_NOT_NULL
//   constant: a table column's plan bit for NOT NULL, at the line.
#define D_DB_DESC_INFO_IF_NOT_NULL  (1u << 1)

// D_DB_DESC_INFO_IF_GENERATED
//   constant: a table column's plan bit for a generated column, at the line.
#define D_DB_DESC_INFO_IF_GENERATED  (1u << 2)

// D_DB_DESC_INFO_IF_TYPED
//   constant: a table column's plan bit for a declared type, at the
// sentence.
#define D_DB_DESC_INFO_IF_TYPED  (1u << 3)

// D_DB_DESC_INFO_IF_KEY
//   constant: a table column's plan bit for a place in the primary key, at
// the sentence.
#define D_DB_DESC_INFO_IF_KEY  (1u << 4)

// D_DB_DESC_INFO_IF_DEFAULT
//   constant: a table column's plan bit for a DEFAULT, at the sentence.
#define D_DB_DESC_INFO_IF_DEFAULT  (1u << 5)

/**
 * @brief A table column's plan: its name, NOT NULL and whether it is
 *        generated at the line; its declared type, its key and its default
 *        at the sentence.
 *
 * @param[in] _object  the column described, a struct dj_db_column_info.
 * @param[in] _ring    the ring in force.
 * @return the plan's bits: the units that apply at the ring.
 */
static
uint32_t
d_internal_db_desc_info_plan(
    const void* _object,
    uint32_t    _ring
)
{
    const struct dj_db_column_info* info =
        (const struct dj_db_column_info*)_object;
    uint32_t                        bits = 0u;

    // at the line: its name, NOT NULL, generated
    if (_ring >= D_DESC_RING_LINE)
    {
        bits |= d_internal_db_desc_has(info->name) ? D_DB_DESC_INFO_IF_NAMED
                                                   : 0u;
        bits |= (info->not_null) ? D_DB_DESC_INFO_IF_NOT_NULL : 0u;
        bits |= (info->generated) ? D_DB_DESC_INFO_IF_GENERATED : 0u;
    }

    // at the sentence: its type, its key, its default
    if (_ring >= D_DESC_RING_SENTENCE)
    {
        bits |= d_internal_db_desc_has(info->type) ? D_DB_DESC_INFO_IF_TYPED
                                                   : 0u;
        bits |= (info->primary_key > 0) ? D_DB_DESC_INFO_IF_KEY : 0u;
        bits |= d_internal_db_desc_has(info->default_sql)
                    ? D_DB_DESC_INFO_IF_DEFAULT
                    : 0u;
    }

    return bits;
}

/**
 * @brief Reads one of a table column's fields; a string db left null or
 *        empty is none, as is a place in the key of 0 or less.
 *
 * @param[in] _object  the column described, a struct dj_db_column_info.
 * @param[in] _field   the field's index in the field list.
 * @return the field's value; none for a field the record does not have.
 */
static
struct dj_ostream_value
d_internal_db_desc_info_read(
    const void* _object,
    uint32_t    _field
)
{
    const struct dj_db_column_info* info =
        (const struct dj_db_column_info*)_object;

    // the field, by its number
    switch (_field)
    {
        case D_DB_DESC_INFO_NAME:
            return d_internal_db_desc_text(info->name);
        case D_DB_DESC_INFO_TYPE:
            return d_internal_db_desc_text(info->type);
        case D_DB_DESC_INFO_DEFAULT:
            return d_internal_db_desc_text(info->default_sql);
        case D_DB_DESC_INFO_KEY:
            return (info->primary_key > 0)
                       ? d_ostream_value_long((long)info->primary_key)
                       : d_ostream_value_none();
        case D_DB_DESC_INFO_NOT_NULL:
            return d_ostream_value_bool((info->not_null) ? 1 : 0);
        case D_DB_DESC_INFO_GENERATED:
            return d_ostream_value_bool((info->generated) ? 1 : 0);
        default:
            return d_ostream_value_none();
    }
}

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_UNITS) )
#if D_DESC_BUILT(LINE, PROVENANCE)
static const struct dj_desc_op dj_internal_db_desc_ops_generated[] =
    { D_DESC_T("generated"), D_DESC_END };
#endif
#if D_DESC_BUILT(LINE, IDENTITY)
static const struct dj_desc_op dj_internal_db_desc_ops_info_named[] =
    { D_DESC_T("named "), D_DESC_F(D_DB_DESC_INFO_NAME), D_DESC_END };
#endif
#if D_DESC_BUILT(SENTENCE, TYPE)
static const struct dj_desc_op dj_internal_db_desc_ops_declared[] =
    { D_DESC_T("Its declared type is "), D_DESC_F(D_DB_DESC_INFO_TYPE),
      D_DESC_T("."), D_DESC_END };
#endif
#if D_DESC_BUILT(SENTENCE, POLICY)
static const struct dj_desc_op dj_internal_db_desc_ops_info_key[] =
    { D_DESC_T("It is place "), D_DESC_F(D_DB_DESC_INFO_KEY),
      D_DESC_T(" of the primary key."), D_DESC_END };
static const struct dj_desc_op dj_internal_db_desc_ops_info_default[] =
    { D_DESC_T("Its default is "), D_DESC_F(D_DB_DESC_INFO_DEFAULT),
      D_DESC_T("."), D_DESC_END };
#endif

static const struct dj_desc_unit dj_internal_db_desc_info_units[] =
{
#if D_DESC_BUILT(LINE, POLICY)
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_CONDITION,
                D_DB_DESC_INFO_IF_NOT_NULL,
                0u,
                dj_internal_db_desc_ops_not_null),
#endif
#if D_DESC_BUILT(LINE, PROVENANCE)
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_PROVENANCE,
                D_DESC_SLOT_ORIGIN,
                D_DB_DESC_INFO_IF_GENERATED,
                0u,
                dj_internal_db_desc_ops_generated),
#endif
    D_DESC_UNIT(D_DESC_RING_NAME,
                D_DESC_LAYER_TYPE,
                D_DESC_SLOT_NOUN,
                0u,
                0u,
                dj_internal_db_desc_ops_column),
#if D_DESC_BUILT(LINE, IDENTITY)
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_IDENTITY,
                D_DESC_SLOT_COMPLEMENT,
                D_DB_DESC_INFO_IF_NAMED,
                0u,
                dj_internal_db_desc_ops_info_named),
#endif
#if D_DESC_BUILT(SENTENCE, TYPE)
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_TYPE,
                D_DESC_SLOT_REMARK,
                D_DB_DESC_INFO_IF_TYPED,
                0u,
                dj_internal_db_desc_ops_declared),
#endif
#if D_DESC_BUILT(SENTENCE, POLICY)
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_REMARK,
                D_DB_DESC_INFO_IF_KEY,
                0u,
                dj_internal_db_desc_ops_info_key),
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_REMARK,
                D_DB_DESC_INFO_IF_DEFAULT,
                0u,
                dj_internal_db_desc_ops_info_default),
#endif
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_UNITS

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_FACTS) )
static const struct dj_desc_field dj_internal_db_desc_info_fields[] =
{
    D_DB_DESC_SEEN("name", "name", D_DESC_LAYER_IDENTITY, 0u),
    D_DB_DESC_SEEN("declared_type", "declared type", D_DESC_LAYER_TYPE, 0u),
    D_DB_DESC_SEEN("default", "default", D_DESC_LAYER_POLICY, 1u),
    D_DB_DESC_SEEN("primary_key", "place in the primary key",
                   D_DESC_LAYER_POLICY, 1u),
    D_DB_DESC_SEEN("not_null", "not null", D_DESC_LAYER_POLICY, 1u),
    D_DB_DESC_SEEN("generated", "generated", D_DESC_LAYER_PROVENANCE, 1u)
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_FACTS

const struct dj_desc_type dj_desc_type_dj_db_column_info =
{
    "db_column_info",
    "table column",
    D_DESC_UNITS_TABLE(dj_internal_db_desc_info_units),
    D_DESC_FIELDS_TABLE(dj_internal_db_desc_info_fields),
    d_internal_db_desc_info_plan,
    d_internal_db_desc_info_read,
    NULL
};


//==============================================================================
// 4.  THE LISTS
//==============================================================================

// D_DB_DESC_LIST_COUNT
//   constant: a list's count, field 0 of each list's field list.
#define D_DB_DESC_LIST_COUNT  0u

// D_DB_DESC_LIST_IF_EMPTY
//   constant: a list's plan bit for an empty list, at the line.
#define D_DB_DESC_LIST_IF_EMPTY  (1u << 0)

// D_DB_DESC_LIST_IF_COUNTED
//   constant: a list's plan bit for its count, at the line.
#define D_DB_DESC_LIST_IF_COUNTED  (1u << 1)

/**
 * @brief A list's plan, by its count: empty, or counted, at the line.
 *
 * @param[in] _count  the list's count.
 * @param[in] _ring   the ring in force.
 * @return the plan's bits.
 */
static
uint32_t
d_internal_db_desc_list_plan(
    size_t   _count,
    uint32_t _ring
)
{
    // below the line, nothing but the noun
    if (_ring < D_DESC_RING_LINE)
    {
        return 0u;
    }

    return (_count == 0u) ? D_DB_DESC_LIST_IF_EMPTY
                          : D_DB_DESC_LIST_IF_COUNTED;
}

/**
 * @brief A column list's plan, as any list's.
 *
 * @param[in] _object  the list described, a struct dj_db_column_list.
 * @param[in] _ring    the ring in force.
 * @return the plan's bits.
 */
static
uint32_t
d_internal_db_desc_column_list_plan(
    const void* _object,
    uint32_t    _ring
)
{
    return d_internal_db_desc_list_plan(
               ((const struct dj_db_column_list*)_object)->count,
               _ring);
}

/**
 * @brief A name list's plan, as any list's.
 *
 * @param[in] _object  the list described, a struct dj_db_name_list.
 * @param[in] _ring    the ring in force.
 * @return the plan's bits.
 */
static
uint32_t
d_internal_db_desc_name_list_plan(
    const void* _object,
    uint32_t    _ring
)
{
    return d_internal_db_desc_list_plan(
               ((const struct dj_db_name_list*)_object)->count,
               _ring);
}

/**
 * @brief Reads a column list's count.
 *
 * @param[in] _object  the list described, a struct dj_db_column_list.
 * @param[in] _field   the field's index in the field list.
 * @return the count; none for a field the record does not have.
 */
static
struct dj_ostream_value
d_internal_db_desc_column_list_read(
    const void* _object,
    uint32_t    _field
)
{
    return (_field == D_DB_DESC_LIST_COUNT)
               ? d_ostream_value_size(
                     ((const struct dj_db_column_list*)_object)->count)
               : d_ostream_value_none();
}

/**
 * @brief Reads a name list's count.
 *
 * @param[in] _object  the list described, a struct dj_db_name_list.
 * @param[in] _field   the field's index in the field list.
 * @return the count; none for a field the record does not have.
 */
static
struct dj_ostream_value
d_internal_db_desc_name_list_read(
    const void* _object,
    uint32_t    _field
)
{
    return (_field == D_DB_DESC_LIST_COUNT)
               ? d_ostream_value_size(
                     ((const struct dj_db_name_list*)_object)->count)
               : d_ostream_value_none();
}

/**
 * @brief A column list's contents: its columns, a list of a table column's
 *        facts, each item under the column's name.
 *
 * @param[in]     _object  the list described, a struct dj_db_column_list.
 * @param[in,out] _sink    the sink, one level down.
 * @return 1 when the sink has stopped; else 0.
 */
static
int
d_internal_db_desc_column_list_contents(
    const void*          _object,
    struct dj_desc_sink* _sink
)
{
    const struct dj_db_column_list* list =
        (const struct dj_db_column_list*)_object;
    const struct dj_db_column_info* column  = NULL;
    int                             stopped = 0;

    // no level for the columns
    if (d_desc_enter_list(_sink,
                          "columns",
                          "columns") == 0)
    {
        return (_sink->stopped != 0u) ? 1 : 0;
    }

    // each column, until the sink stops
    for (size_t index = 0u;
         ( (list->columns != NULL)  &&
           (index < list->count)    &&
           (stopped == 0) );
         ++index)
    {
        column = &list->columns[index];

        // no level for the column: the sink's limit, or it has stopped
        if (d_desc_enter(_sink,
                         d_internal_db_desc_has(column->name)
                             ? column->name
                             : "column",
                         NULL) == 0)
        {
            stopped = (_sink->stopped != 0u) ? 1 : 0;

            break;
        }

        stopped = (d_desc_facts(&dj_desc_type_dj_db_column_info,
                                column,
                                _sink) > 0) ? 1 : 0;
        d_desc_leave(_sink);
    }

    d_desc_leave(_sink);

    return ( (stopped != 0) ||
             (_sink->stopped != 0u) ) ? 1 : 0;
}

/**
 * @brief A name list's contents: its names, a list of "name" facts.
 *
 * @param[in]     _object  the list described, a struct dj_db_name_list.
 * @param[in,out] _sink    the sink, one level down.
 * @return 1 when the sink has stopped; else 0.
 */
static
int
d_internal_db_desc_name_list_contents(
    const void*          _object,
    struct dj_desc_sink* _sink
)
{
    const struct dj_db_name_list* list =
        (const struct dj_db_name_list*)_object;
    int                           stopped = 0;

    // no level for the names
    if (d_desc_enter_list(_sink,
                          "names",
                          "names") == 0)
    {
        return (_sink->stopped != 0u) ? 1 : 0;
    }

    // each name, until the sink stops
    for (size_t index = 0u;
         ( (list->names != NULL)  &&
           (index < list->count)  &&
           (stopped == 0) );
         ++index)
    {
        stopped = d_desc_emit(_sink,
                              "name",
                              NULL,
                              d_ostream_value_text(list->names[index]),
                              D_DESC_LAYER_CONTENTS,
                              0u,
                              D_DESC_TRUTH_OBSERVED);
    }

    d_desc_leave(_sink);

    return stopped;
}

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_UNITS) )
static const struct dj_desc_op dj_internal_db_desc_ops_column_list[] =
    { D_DESC_T("column list"), D_DESC_END };
static const struct dj_desc_op dj_internal_db_desc_ops_name_list[] =
    { D_DESC_T("name list"), D_DESC_END };
#if D_DESC_BUILT(LINE, STATE)
static const struct dj_desc_op dj_internal_db_desc_ops_empty[] =
    { D_DESC_T("empty"), D_DESC_END };
#endif
#if D_DESC_BUILT(LINE, CONTENTS)
static const struct dj_desc_op dj_internal_db_desc_ops_columns[] =
    { D_DESC_F(D_DB_DESC_LIST_COUNT), D_DESC_T(" column"), D_DESC_PL,
      D_DESC_END };
static const struct dj_desc_op dj_internal_db_desc_ops_names[] =
    { D_DESC_F(D_DB_DESC_LIST_COUNT), D_DESC_T(" name"), D_DESC_PL,
      D_DESC_END };
#endif

static const struct dj_desc_unit dj_internal_db_desc_column_list_units[] =
{
#if D_DESC_BUILT(LINE, STATE)
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_STATE,
                D_DESC_SLOT_CONDITION,
                D_DB_DESC_LIST_IF_EMPTY,
                0u,
                dj_internal_db_desc_ops_empty),
#endif
    D_DESC_UNIT(D_DESC_RING_NAME,
                D_DESC_LAYER_TYPE,
                D_DESC_SLOT_NOUN,
                0u,
                0u,
                dj_internal_db_desc_ops_column_list),
#if D_DESC_BUILT(LINE, CONTENTS)
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_CONTENTS,
                D_DESC_SLOT_WITH,
                D_DB_DESC_LIST_IF_COUNTED,
                0u,
                dj_internal_db_desc_ops_columns),
#endif
};

static const struct dj_desc_unit dj_internal_db_desc_name_list_units[] =
{
#if D_DESC_BUILT(LINE, STATE)
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_STATE,
                D_DESC_SLOT_CONDITION,
                D_DB_DESC_LIST_IF_EMPTY,
                0u,
                dj_internal_db_desc_ops_empty),
#endif
    D_DESC_UNIT(D_DESC_RING_NAME,
                D_DESC_LAYER_TYPE,
                D_DESC_SLOT_NOUN,
                0u,
                0u,
                dj_internal_db_desc_ops_name_list),
#if D_DESC_BUILT(LINE, CONTENTS)
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_CONTENTS,
                D_DESC_SLOT_WITH,
                D_DB_DESC_LIST_IF_COUNTED,
                0u,
                dj_internal_db_desc_ops_names),
#endif
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_UNITS

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_FACTS) )
static const struct dj_desc_field dj_internal_db_desc_column_list_fields[] =
{
    D_DB_DESC_SEEN("count", "columns", D_DESC_LAYER_CONTENTS, 0u)
};

static const struct dj_desc_field dj_internal_db_desc_name_list_fields[] =
{
    D_DB_DESC_SEEN("count", "names", D_DESC_LAYER_CONTENTS, 0u)
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_FACTS

const struct dj_desc_type dj_desc_type_dj_db_column_list =
{
    "db_column_list",
    "column list",
    D_DESC_UNITS_TABLE(dj_internal_db_desc_column_list_units),
    D_DESC_FIELDS_TABLE(dj_internal_db_desc_column_list_fields),
    d_internal_db_desc_column_list_plan,
    d_internal_db_desc_column_list_read,
    d_internal_db_desc_column_list_contents
};

const struct dj_desc_type dj_desc_type_dj_db_name_list =
{
    "db_name_list",
    "name list",
    D_DESC_UNITS_TABLE(dj_internal_db_desc_name_list_units),
    D_DESC_FIELDS_TABLE(dj_internal_db_desc_name_list_fields),
    d_internal_db_desc_name_list_plan,
    d_internal_db_desc_name_list_read,
    d_internal_db_desc_name_list_contents
};


//==============================================================================
// 5.  WAITING
//==============================================================================

// D_DB_DESC_WAIT_SOCKET
//   constant: a wait's socket, field 0 of its field list.
#define D_DB_DESC_WAIT_SOCKET  0u

// D_DB_DESC_WAIT_READ
//   constant: whether a wait is for a readable socket, field 1.
#define D_DB_DESC_WAIT_READ  1u

// D_DB_DESC_WAIT_WRITE
//   constant: whether a wait is for a writable socket, field 2.
#define D_DB_DESC_WAIT_WRITE  2u

// D_DB_DESC_WAIT_TIMEOUT
//   constant: whether a wait has a deadline, field 3.
#define D_DB_DESC_WAIT_TIMEOUT  3u

// D_DB_DESC_WAIT_TIMEOUT_MS
//   constant: a wait's deadline from now, in milliseconds, field 4.
#define D_DB_DESC_WAIT_TIMEOUT_MS  4u

// D_DB_DESC_WAIT_DEADLINE
//   constant: the deadline the layer keeps, in seconds, field 5.
#define D_DB_DESC_WAIT_DEADLINE  5u

// D_DB_DESC_WAIT_STATE
//   constant: what the call keeps between continuations, field 6.
#define D_DB_DESC_WAIT_STATE  6u

// D_DB_DESC_WAIT_IF_IDLE
//   constant: a wait's plan bit for waiting on nothing, at the line.
#define D_DB_DESC_WAIT_IF_IDLE  (1u << 0)

// D_DB_DESC_WAIT_IF_READ
//   constant: a wait's plan bit for reading alone, at the line.
#define D_DB_DESC_WAIT_IF_READ  (1u << 1)

// D_DB_DESC_WAIT_IF_WRITE
//   constant: a wait's plan bit for writing alone, at the line.
#define D_DB_DESC_WAIT_IF_WRITE  (1u << 2)

// D_DB_DESC_WAIT_IF_EITHER
//   constant: a wait's plan bit for reading or writing, at the line.
#define D_DB_DESC_WAIT_IF_EITHER  (1u << 3)

// D_DB_DESC_WAIT_IF_TIMEOUT
//   constant: a wait's plan bit for a deadline, at the line.
#define D_DB_DESC_WAIT_IF_TIMEOUT  (1u << 4)

// D_DB_DESC_WAIT_IF_SOCKET
//   constant: a wait's plan bit for a socket, in detail.
#define D_DB_DESC_WAIT_IF_SOCKET  (1u << 5)

// D_DB_DESC_WAIT_IF_DEADLINE
//   constant: a wait's plan bit for a deadline the layer keeps, in detail.
#define D_DB_DESC_WAIT_IF_DEADLINE  (1u << 6)

/**
 * @brief A wait's plan: what it waits for at the line, or that it waits for
 *        nothing; its socket and the layer's deadline in detail.
 *
 * @param[in] _object  the wait described, a struct dj_db_pending.
 * @param[in] _ring    the ring in force.
 * @return the plan's bits.
 */
static
uint32_t
d_internal_db_desc_wait_plan(
    const void* _object,
    uint32_t    _ring
)
{
    const struct dj_db_pending* wait  = (const struct dj_db_pending*)_object;
    const unsigned              read  = wait->events & D_DB_WAIT_READ;
    const unsigned              write = wait->events & D_DB_WAIT_WRITE;
    uint32_t                    bits  = 0u;

    // at the line: what it waits for
    if (_ring >= D_DESC_RING_LINE)
    {
        if ( (read != 0u) &&
             (write != 0u) )
        {
            bits |= D_DB_DESC_WAIT_IF_EITHER;
        }
        else if (read != 0u)
        {
            bits |= D_DB_DESC_WAIT_IF_READ;
        }
        else if (write != 0u)
        {
            bits |= D_DB_DESC_WAIT_IF_WRITE;
        }

        bits |= ((wait->events & D_DB_WAIT_TIMEOUT) != 0u)
                    ? D_DB_DESC_WAIT_IF_TIMEOUT
                    : 0u;
        bits |= (wait->events == 0u) ? D_DB_DESC_WAIT_IF_IDLE : 0u;
    }

    // in detail: the socket and the layer's own deadline
    if (_ring >= D_DESC_RING_DETAILED)
    {
        bits |= (wait->socket != D_DB_SOCKET_NONE) ? D_DB_DESC_WAIT_IF_SOCKET
                                                   : 0u;
        bits |= (wait->deadline != 0.0) ? D_DB_DESC_WAIT_IF_DEADLINE : 0u;
    }

    return bits;
}

/**
 * @brief Reads one of a wait's fields; no socket is none, and so are a
 *        timeout without D_DB_WAIT_TIMEOUT and a deadline of 0.
 *
 * @param[in] _object  the wait described, a struct dj_db_pending.
 * @param[in] _field   the field's index in the field list.
 * @return the field's value; none for a field the record does not have.
 */
static
struct dj_ostream_value
d_internal_db_desc_wait_read(
    const void* _object,
    uint32_t    _field
)
{
    const struct dj_db_pending* wait = (const struct dj_db_pending*)_object;

    // the field, by its number
    switch (_field)
    {
        case D_DB_DESC_WAIT_SOCKET:
            return (wait->socket != D_DB_SOCKET_NONE)
                       ? d_ostream_value_size((size_t)wait->socket)
                       : d_ostream_value_none();
        case D_DB_DESC_WAIT_READ:
            return d_ostream_value_bool(
                       ((wait->events & D_DB_WAIT_READ) != 0u) ? 1 : 0);
        case D_DB_DESC_WAIT_WRITE:
            return d_ostream_value_bool(
                       ((wait->events & D_DB_WAIT_WRITE) != 0u) ? 1 : 0);
        case D_DB_DESC_WAIT_TIMEOUT:
            return d_ostream_value_bool(
                       ((wait->events & D_DB_WAIT_TIMEOUT) != 0u) ? 1 : 0);
        case D_DB_DESC_WAIT_TIMEOUT_MS:
            return ((wait->events & D_DB_WAIT_TIMEOUT) != 0u)
                       ? d_ostream_value_ulong((unsigned long)wait->timeout_ms)
                       : d_ostream_value_none();
        case D_DB_DESC_WAIT_DEADLINE:
            return (wait->deadline != 0.0)
                       ? d_ostream_value_real(wait->deadline)
                       : d_ostream_value_none();
        case D_DB_DESC_WAIT_STATE:
            return d_ostream_value_ulong((unsigned long)wait->state);
        default:
            return d_ostream_value_none();
    }
}

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_UNITS) )
static const struct dj_desc_op dj_internal_db_desc_ops_wait[] =
    { D_DESC_T("database wait"), D_DESC_END };
#if D_DESC_BUILT(LINE, STATE)
static const struct dj_desc_op dj_internal_db_desc_ops_idle[] =
    { D_DESC_T("idle"), D_DESC_END };
static const struct dj_desc_op dj_internal_db_desc_ops_to_read[] =
    { D_DESC_T("to read"), D_DESC_END };
static const struct dj_desc_op dj_internal_db_desc_ops_to_write[] =
    { D_DESC_T("to write"), D_DESC_END };
static const struct dj_desc_op dj_internal_db_desc_ops_to_either[] =
    { D_DESC_T("to read or write"), D_DESC_END };
static const struct dj_desc_op dj_internal_db_desc_ops_timeout[] =
    { D_DESC_T("a "), D_DESC_F(D_DB_DESC_WAIT_TIMEOUT_MS),
      D_DESC_T(" ms timeout"), D_DESC_END };
#endif
#if D_DESC_BUILT(DETAILED, IDENTITY)
static const struct dj_desc_op dj_internal_db_desc_ops_socket[] =
    { D_DESC_T("Its socket is "), D_DESC_F(D_DB_DESC_WAIT_SOCKET),
      D_DESC_T("."), D_DESC_END };
#endif
#if D_DESC_BUILT(DETAILED, STATE)
static const struct dj_desc_op dj_internal_db_desc_ops_deadline[] =
    { D_DESC_T("The layer's deadline is at "),
      D_DESC_F(D_DB_DESC_WAIT_DEADLINE), D_DESC_T(" seconds."), D_DESC_END };
#endif

static const struct dj_desc_unit dj_internal_db_desc_wait_units[] =
{
#if D_DESC_BUILT(LINE, STATE)
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_STATE,
                D_DESC_SLOT_CONDITION,
                D_DB_DESC_WAIT_IF_IDLE,
                0u,
                dj_internal_db_desc_ops_idle),
#endif
    D_DESC_UNIT(D_DESC_RING_NAME,
                D_DESC_LAYER_TYPE,
                D_DESC_SLOT_NOUN,
                0u,
                0u,
                dj_internal_db_desc_ops_wait),
#if D_DESC_BUILT(LINE, STATE)
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_STATE,
                D_DESC_SLOT_COMPLEMENT,
                D_DB_DESC_WAIT_IF_READ,
                0u,
                dj_internal_db_desc_ops_to_read),
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_STATE,
                D_DESC_SLOT_COMPLEMENT,
                D_DB_DESC_WAIT_IF_WRITE,
                0u,
                dj_internal_db_desc_ops_to_write),
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_STATE,
                D_DESC_SLOT_COMPLEMENT,
                D_DB_DESC_WAIT_IF_EITHER,
                0u,
                dj_internal_db_desc_ops_to_either),
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_STATE,
                D_DESC_SLOT_WITH,
                D_DB_DESC_WAIT_IF_TIMEOUT,
                0u,
                dj_internal_db_desc_ops_timeout),
#endif
#if D_DESC_BUILT(DETAILED, IDENTITY)
    D_DESC_UNIT(D_DESC_RING_DETAILED,
                D_DESC_LAYER_IDENTITY,
                D_DESC_SLOT_REMARK,
                D_DB_DESC_WAIT_IF_SOCKET,
                0u,
                dj_internal_db_desc_ops_socket),
#endif
#if D_DESC_BUILT(DETAILED, STATE)
    D_DESC_UNIT(D_DESC_RING_DETAILED,
                D_DESC_LAYER_STATE,
                D_DESC_SLOT_REMARK,
                D_DB_DESC_WAIT_IF_DEADLINE,
                0u,
                dj_internal_db_desc_ops_deadline),
#endif
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_UNITS

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_FACTS) )
static const struct dj_desc_field dj_internal_db_desc_wait_fields[] =
{
    D_DB_DESC_SEEN("socket", "socket", D_DESC_LAYER_IDENTITY, 1u),
    D_DB_DESC_SEEN("read", "waits to read", D_DESC_LAYER_STATE, 0u),
    D_DB_DESC_SEEN("write", "waits to write", D_DESC_LAYER_STATE, 0u),
    D_DB_DESC_SEEN("timeout", "has a timeout", D_DESC_LAYER_STATE, 0u),
    D_DB_DESC_SEEN("timeout_ms", "timeout in ms", D_DESC_LAYER_STATE, 1u),
    D_DB_DESC_SEEN("deadline", "the layer's deadline", D_DESC_LAYER_STATE,
                   2u),
    D_DB_DESC_SEEN("state", "state", D_DESC_LAYER_STATE, 3u)
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_FACTS

const struct dj_desc_type dj_desc_type_dj_db_pending =
{
    "db_pending",
    "database wait",
    D_DESC_UNITS_TABLE(dj_internal_db_desc_wait_units),
    D_DESC_FIELDS_TABLE(dj_internal_db_desc_wait_fields),
    d_internal_db_desc_wait_plan,
    d_internal_db_desc_wait_read,
    NULL
};

#if D_DB_DESC_ROWS_BUILT


//==============================================================================
// 6.  A VALUE
//==============================================================================

// D_DB_DESC_VALUE_COUNT
//   constant: the value types db names, NULL to BLOB; a type past them reads
// as NULL.
#define D_DB_DESC_VALUE_COUNT  5u

// D_DB_DESC_VALUE_TYPE
//   constant: a value's type, field 0 of its field list.
#define D_DB_DESC_VALUE_TYPE  0u

// D_DB_DESC_VALUE_VALUE
//   constant: a value itself, field 1.
#define D_DB_DESC_VALUE_VALUE  1u

// D_DB_DESC_VALUE_SIZE
//   constant: a text's or a blob's bytes, field 2.
#define D_DB_DESC_VALUE_SIZE  2u

// D_DB_DESC_VALUE_IF_EMPTY
//   constant: a value's plan bit for an empty text or blob, at the line;
// above the types' bits.
#define D_DB_DESC_VALUE_IF_EMPTY  (1u << 8)

// D_DB_DESC_VALUE_IF_EQUAL
//   constant: a value's plan bit for a number's value, at the line.
#define D_DB_DESC_VALUE_IF_EQUAL  (1u << 9)

// D_DB_DESC_VALUE_IF_BYTES
//   constant: a value's plan bit for a text's or a blob's bytes, at the
// line.
#define D_DB_DESC_VALUE_IF_BYTES  (1u << 10)

// D_DB_DESC_VALUE_IF_READS
//   constant: a value's plan bit for a text's words, at the sentence.
#define D_DB_DESC_VALUE_IF_READS  (1u << 11)

// the value types' words, enum dj_db_value_type's order
static const char* const dj_internal_db_desc_value_keys[] =
{
    "null", "integer", "real", "text", "blob"
};

/**
 * @brief A value's type, NULL for one db does not name.
 *
 * @param[in] _value  the value.
 * @return the type; D_DB_VALUE_NULL past the last db names.
 */
static
unsigned
d_internal_db_desc_value_type(
    const struct dj_db_value* _value
)
{
    return ((unsigned)_value->type < D_DB_DESC_VALUE_COUNT)
               ? (unsigned)_value->type
               : (unsigned)D_DB_VALUE_NULL;
}

/**
 * @brief A value's plan: its type at every ring, for the noun; a number's
 *        value, or a text's or blob's bytes, at the line; a text's words at
 *        the sentence.
 *
 * @param[in] _object  the value described, a struct dj_db_value.
 * @param[in] _ring    the ring in force.
 * @return the plan's bits: the units that apply at the ring, and the type's.
 */
static
uint32_t
d_internal_db_desc_value_plan(
    const void* _object,
    uint32_t    _ring
)
{
    const struct dj_db_value* value = (const struct dj_db_value*)_object;
    const unsigned            type  = d_internal_db_desc_value_type(value);
    uint32_t                  bits  = 1u << type;

    // at the line: a number's value, or how many bytes, or empty
    if (_ring >= D_DESC_RING_LINE)
    {
        switch (type)
        {
            case D_DB_VALUE_INTEGER:
            case D_DB_VALUE_REAL:
                bits |= D_DB_DESC_VALUE_IF_EQUAL;
                break;
            case D_DB_VALUE_TEXT:
            case D_DB_VALUE_BLOB:
                bits |= (value->size == 0u) ? D_DB_DESC_VALUE_IF_EMPTY
                                            : D_DB_DESC_VALUE_IF_BYTES;
                break;
            default:
                break;
        }
    }

    // at the sentence: what a text says
    if ( (_ring >= D_DESC_RING_SENTENCE)  &&
         (type == D_DB_VALUE_TEXT)        &&
         (value->size != 0u)              &&
         (value->as.text != NULL) )
    {
        bits |= D_DB_DESC_VALUE_IF_READS;
    }

    return bits;
}

/**
 * @brief Reads one of a value's fields: a number or a text as itself, a
 *        blob's bytes as none; the size of a text or a blob alone.
 *
 * @param[in] _object  the value described, a struct dj_db_value.
 * @param[in] _field   the field's index in the field list.
 * @return the field's value; none for a field the record does not have.
 */
static
struct dj_ostream_value
d_internal_db_desc_value_read(
    const void* _object,
    uint32_t    _field
)
{
    const struct dj_db_value* value = (const struct dj_db_value*)_object;
    const unsigned            type  = d_internal_db_desc_value_type(value);

    // the field, by its number
    switch (_field)
    {
        case D_DB_DESC_VALUE_TYPE:
            return d_ostream_value_text(dj_internal_db_desc_value_keys[type]);
        case D_DB_DESC_VALUE_VALUE:
            switch (type)
            {
                case D_DB_VALUE_INTEGER:
                    return d_ostream_value_int64(value->as.integer);
                case D_DB_VALUE_REAL:
                    return d_ostream_value_real(value->as.real);
                case D_DB_VALUE_TEXT:
                    return d_ostream_value_text_n(value->as.text,
                                                  value->size);
                default:
                    return d_ostream_value_none();
            }
        case D_DB_DESC_VALUE_SIZE:
            return ( (type == D_DB_VALUE_TEXT) ||
                     (type == D_DB_VALUE_BLOB) )
                       ? d_ostream_value_size(value->size)
                       : d_ostream_value_none();
        default:
            return d_ostream_value_none();
    }
}

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_UNITS) )
static const struct dj_desc_op dj_internal_db_desc_ops_null[] =
    { D_DESC_T("NULL value"), D_DESC_END };
static const struct dj_desc_op dj_internal_db_desc_ops_int_value[] =
    { D_DESC_T("integer"), D_DESC_END };
static const struct dj_desc_op dj_internal_db_desc_ops_real_value[] =
    { D_DESC_T("real number"), D_DESC_END };
static const struct dj_desc_op dj_internal_db_desc_ops_text_value[] =
    { D_DESC_T("text value"), D_DESC_END };
static const struct dj_desc_op dj_internal_db_desc_ops_blob_value[] =
    { D_DESC_T("blob"), D_DESC_END };
#if D_DESC_BUILT(LINE, STATE)
static const struct dj_desc_op dj_internal_db_desc_ops_equal[] =
    { D_DESC_T("equal to "), D_DESC_F(D_DB_DESC_VALUE_VALUE), D_DESC_END };
static const struct dj_desc_op dj_internal_db_desc_ops_bytes[] =
    { D_DESC_F(D_DB_DESC_VALUE_SIZE), D_DESC_T(" byte"), D_DESC_PL,
      D_DESC_END };
#endif
#if D_DESC_BUILT(SENTENCE, STATE)
static const struct dj_desc_op dj_internal_db_desc_ops_reads[] =
    { D_DESC_T("It reads \""), D_DESC_F(D_DB_DESC_VALUE_VALUE),
      D_DESC_T("\"."), D_DESC_END };
#endif

// D_DB_DESC_VALUE_NOUN
//   macro: the noun unit of a value type.
// A macro, so that it can stand in a static table's initialiser.
#define D_DB_DESC_VALUE_NOUN(type_, ops_)                                      \
    D_DESC_UNIT(D_DESC_RING_NAME,                                              \
                D_DESC_LAYER_TYPE,                                             \
                D_DESC_SLOT_NOUN,                                              \
                1u << (type_),                                                 \
                0u,                                                            \
                (ops_))

static const struct dj_desc_unit dj_internal_db_desc_value_units[] =
{
#if D_DESC_BUILT(LINE, STATE)
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_STATE,
                D_DESC_SLOT_CONDITION,
                D_DB_DESC_VALUE_IF_EMPTY,
                0u,
                dj_internal_db_desc_ops_empty),
#endif
    D_DB_DESC_VALUE_NOUN(D_DB_VALUE_NULL,
                         dj_internal_db_desc_ops_null),
    D_DB_DESC_VALUE_NOUN(D_DB_VALUE_INTEGER,
                         dj_internal_db_desc_ops_int_value),
    D_DB_DESC_VALUE_NOUN(D_DB_VALUE_REAL,
                         dj_internal_db_desc_ops_real_value),
    D_DB_DESC_VALUE_NOUN(D_DB_VALUE_TEXT,
                         dj_internal_db_desc_ops_text_value),
    D_DB_DESC_VALUE_NOUN(D_DB_VALUE_BLOB,
                         dj_internal_db_desc_ops_blob_value),
#if D_DESC_BUILT(LINE, STATE)
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_STATE,
                D_DESC_SLOT_COMPLEMENT,
                D_DB_DESC_VALUE_IF_EQUAL,
                0u,
                dj_internal_db_desc_ops_equal),
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_STATE,
                D_DESC_SLOT_WITH,
                D_DB_DESC_VALUE_IF_BYTES,
                0u,
                dj_internal_db_desc_ops_bytes),
#endif
#if D_DESC_BUILT(SENTENCE, STATE)
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_STATE,
                D_DESC_SLOT_REMARK,
                D_DB_DESC_VALUE_IF_READS,
                0u,
                dj_internal_db_desc_ops_reads),
#endif
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_UNITS

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_FACTS) )
static const struct dj_desc_field dj_internal_db_desc_value_fields[] =
{
    D_DB_DESC_SEEN("value_type", "value type", D_DESC_LAYER_TYPE, 0u),
    D_DB_DESC_SEEN("value", "value", D_DESC_LAYER_STATE, 0u),
    D_DB_DESC_SEEN("size", "bytes", D_DESC_LAYER_STATE, 1u)
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_FACTS

const struct dj_desc_type dj_desc_type_dj_db_value =
{
    "db_value",
    "database value",
    D_DESC_UNITS_TABLE(dj_internal_db_desc_value_units),
    D_DESC_FIELDS_TABLE(dj_internal_db_desc_value_fields),
    d_internal_db_desc_value_plan,
    d_internal_db_desc_value_read,
    NULL
};


//==============================================================================
// 7.  A FIELD
//==============================================================================

// D_DB_DESC_FIELD_NAME
//   constant: a field's name, field 0 of its field list.
#define D_DB_DESC_FIELD_NAME  0u

// D_DB_DESC_FIELD_TYPE
//   constant: a field's type, field 1.
#define D_DB_DESC_FIELD_TYPE  1u

// D_DB_DESC_FIELD_TYPE_NAME
//   constant: the vendor's name for a field's type, field 2.
#define D_DB_DESC_FIELD_TYPE_NAME  2u

// D_DB_DESC_FIELD_TYPE_WORD
//   constant: a field's type in prose, which the units read past the field
// list's three: the facts give the type as field 1 does.
#define D_DB_DESC_FIELD_TYPE_WORD  3u

// D_DB_DESC_FIELD_IF_NAMED
//   constant: a field's plan bit for a name, at the line.
#define D_DB_DESC_FIELD_IF_NAMED  (1u << 0)

// D_DB_DESC_FIELD_IF_TYPED
//   constant: a field's plan bit for a type in db's vocabulary, at the
// sentence.
#define D_DB_DESC_FIELD_IF_TYPED  (1u << 1)

// D_DB_DESC_FIELD_IF_VENDOR
//   constant: a field's plan bit for the vendor's name for its type, at the
// sentence.
#define D_DB_DESC_FIELD_IF_VENDOR  (1u << 2)

/**
 * @brief A field's plan: its name at the line; its type and the vendor's
 *        name for it at the sentence.
 *
 * @param[in] _object  the field described, a struct dj_db_field.
 * @param[in] _ring    the ring in force.
 * @return the plan's bits.
 */
static
uint32_t
d_internal_db_desc_field_plan(
    const void* _object,
    uint32_t    _ring
)
{
    const struct dj_db_field* field = (const struct dj_db_field*)_object;
    uint32_t                  bits  = 0u;

    // at the line: its name
    if ( (_ring >= D_DESC_RING_LINE) &&
         (d_internal_db_desc_has(field->name)) )
    {
        bits |= D_DB_DESC_FIELD_IF_NAMED;
    }

    // at the sentence: its type, and the vendor's name for it
    if (_ring >= D_DESC_RING_SENTENCE)
    {
        bits |= (d_internal_db_desc_type(field->type) != 0u)
                    ? D_DB_DESC_FIELD_IF_TYPED
                    : 0u;
        bits |= d_internal_db_desc_has(field->type_name)
                    ? D_DB_DESC_FIELD_IF_VENDOR
                    : 0u;
    }

    return bits;
}

/**
 * @brief Reads one of a field's fields; a string db left null or empty is
 *        none.
 *
 * @param[in] _object  the field described, a struct dj_db_field.
 * @param[in] _field   the field's index in the field list.
 * @return the field's value; none for a field the record does not have.
 */
static
struct dj_ostream_value
d_internal_db_desc_field_read(
    const void* _object,
    uint32_t    _field
)
{
    const struct dj_db_field* field = (const struct dj_db_field*)_object;

    // the field, by its number
    switch (_field)
    {
        case D_DB_DESC_FIELD_NAME:
            return d_internal_db_desc_text(field->name);
        case D_DB_DESC_FIELD_TYPE:
            return d_internal_db_desc_type_key(field->type);
        case D_DB_DESC_FIELD_TYPE_NAME:
            return d_internal_db_desc_text(field->type_name);
        case D_DB_DESC_FIELD_TYPE_WORD:
            return d_ostream_value_text(
                       dj_internal_db_desc_type_words[
                           d_internal_db_desc_type(field->type)]);
        default:
            return d_ostream_value_none();
    }
}

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_UNITS) )
static const struct dj_desc_op dj_internal_db_desc_ops_field[] =
    { D_DESC_T("field"), D_DESC_END };
#if D_DESC_BUILT(LINE, IDENTITY)
static const struct dj_desc_op dj_internal_db_desc_ops_field_named[] =
    { D_DESC_T("named "), D_DESC_F(D_DB_DESC_FIELD_NAME), D_DESC_END };
#endif
#if D_DESC_BUILT(SENTENCE, TYPE)
static const struct dj_desc_op dj_internal_db_desc_ops_field_type[] =
    { D_DESC_T("Its type is "), D_DESC_F(D_DB_DESC_FIELD_TYPE_WORD),
      D_DESC_T("."), D_DESC_END };
static const struct dj_desc_op dj_internal_db_desc_ops_vendor[] =
    { D_DESC_T("The vendor calls its type "),
      D_DESC_F(D_DB_DESC_FIELD_TYPE_NAME), D_DESC_T("."), D_DESC_END };
#endif

static const struct dj_desc_unit dj_internal_db_desc_field_units[] =
{
    D_DESC_UNIT(D_DESC_RING_NAME,
                D_DESC_LAYER_TYPE,
                D_DESC_SLOT_NOUN,
                0u,
                0u,
                dj_internal_db_desc_ops_field),
#if D_DESC_BUILT(LINE, IDENTITY)
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_IDENTITY,
                D_DESC_SLOT_COMPLEMENT,
                D_DB_DESC_FIELD_IF_NAMED,
                0u,
                dj_internal_db_desc_ops_field_named),
#endif
#if D_DESC_BUILT(SENTENCE, TYPE)
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_TYPE,
                D_DESC_SLOT_REMARK,
                D_DB_DESC_FIELD_IF_TYPED,
                0u,
                dj_internal_db_desc_ops_field_type),
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_TYPE,
                D_DESC_SLOT_REMARK,
                D_DB_DESC_FIELD_IF_VENDOR,
                0u,
                dj_internal_db_desc_ops_vendor),
#endif
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_UNITS

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_FACTS) )
static const struct dj_desc_field dj_internal_db_desc_field_fields[] =
{
    D_DB_DESC_SEEN("name", "name", D_DESC_LAYER_IDENTITY, 0u),
    D_DB_DESC_SEEN("data_type", "data type", D_DESC_LAYER_TYPE, 0u),
    D_DB_DESC_SEEN("type_name", "vendor's type", D_DESC_LAYER_TYPE, 1u)
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_FACTS

const struct dj_desc_type dj_desc_type_dj_db_field =
{
    "db_field",
    "result field",
    D_DESC_UNITS_TABLE(dj_internal_db_desc_field_units),
    D_DESC_FIELDS_TABLE(dj_internal_db_desc_field_fields),
    d_internal_db_desc_field_plan,
    d_internal_db_desc_field_read,
    NULL
};


//==============================================================================
// 8.  THE ROWS
//==============================================================================

// D_DB_DESC_ROWS_COLUMNS
//   constant: the rows' columns, field 0 of their field list.
#define D_DB_DESC_ROWS_COLUMNS  0u

// D_DB_DESC_ROWS_ROWS
//   constant: the rows' count, field 1.
#define D_DB_DESC_ROWS_ROWS  1u

// D_DB_DESC_ROWS_IF_EMPTY
//   constant: the rows' plan bit for no rows, at the line.
#define D_DB_DESC_ROWS_IF_EMPTY  (1u << 0)

// D_DB_DESC_ROWS_IF_ROWS
//   constant: the rows' plan bit for their count, at the line.
#define D_DB_DESC_ROWS_IF_ROWS  (1u << 1)

// D_DB_DESC_ROWS_IF_COLUMNS
//   constant: the rows' plan bit for their columns, at the line.
#define D_DB_DESC_ROWS_IF_COLUMNS  (1u << 2)

/**
 * @brief The rows' plan: none, or how many, and how many columns, at the
 *        line.
 *
 * @param[in] _object  the rows described, a struct dj_db_rows.
 * @param[in] _ring    the ring in force.
 * @return the plan's bits.
 */
static
uint32_t
d_internal_db_desc_rows_plan(
    const void* _object,
    uint32_t    _ring
)
{
    const struct dj_db_rows* rows = (const struct dj_db_rows*)_object;
    uint32_t                 bits = 0u;

    // at the line: the counts
    if (_ring >= D_DESC_RING_LINE)
    {
        bits |= (rows->row_count == 0u) ? D_DB_DESC_ROWS_IF_EMPTY
                                        : D_DB_DESC_ROWS_IF_ROWS;
        bits |= (rows->column_count != 0u) ? D_DB_DESC_ROWS_IF_COLUMNS : 0u;
    }

    return bits;
}

/**
 * @brief Reads one of the rows' counts.
 *
 * @param[in] _object  the rows described, a struct dj_db_rows.
 * @param[in] _field   the field's index in the field list.
 * @return the count; none for a field the record does not have.
 */
static
struct dj_ostream_value
d_internal_db_desc_rows_read(
    const void* _object,
    uint32_t    _field
)
{
    const struct dj_db_rows* rows = (const struct dj_db_rows*)_object;

    // the field, by its number
    switch (_field)
    {
        case D_DB_DESC_ROWS_COLUMNS:
            return d_ostream_value_size(rows->column_count);
        case D_DB_DESC_ROWS_ROWS:
            return d_ostream_value_size(rows->row_count);
        default:
            return d_ostream_value_none();
    }
}

/**
 * @brief The rows' contents: their columns, a list of a field's facts, each
 *        item under the field's name, which another may have too.
 *
 * @param[in]     _object  the rows described, a struct dj_db_rows.
 * @param[in,out] _sink    the sink, one level down.
 * @return 1 when the sink has stopped; else 0.
 */
static
int
d_internal_db_desc_rows_contents(
    const void*          _object,
    struct dj_desc_sink* _sink
)
{
    const struct dj_db_rows*  rows    = (const struct dj_db_rows*)_object;
    const struct dj_db_field* field   = NULL;
    int                       stopped = 0;

    // no level for the columns
    if (d_desc_enter_list(_sink,
                          "columns",
                          "columns") == 0)
    {
        return (_sink->stopped != 0u) ? 1 : 0;
    }

    // each column, until the sink stops
    for (size_t index = 0u;
         ( (rows->columns != NULL)       &&
           (index < rows->column_count)  &&
           (stopped == 0) );
         ++index)
    {
        field = &rows->columns[index];

        // no level for the column: the sink's limit, or it has stopped
        if (d_desc_enter(_sink,
                         d_internal_db_desc_has(field->name)
                             ? field->name
                             : "column",
                         NULL) == 0)
        {
            stopped = (_sink->stopped != 0u) ? 1 : 0;

            break;
        }

        stopped = (d_desc_facts(&dj_desc_type_dj_db_field,
                                field,
                                _sink) > 0) ? 1 : 0;
        d_desc_leave(_sink);
    }

    d_desc_leave(_sink);

    return ( (stopped != 0) ||
             (_sink->stopped != 0u) ) ? 1 : 0;
}

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_UNITS) )
static const struct dj_desc_op dj_internal_db_desc_ops_result[] =
    { D_DESC_T("query result"), D_DESC_END };
#if D_DESC_BUILT(LINE, CONTENTS)
static const struct dj_desc_op dj_internal_db_desc_ops_rows[] =
    { D_DESC_F(D_DB_DESC_ROWS_ROWS), D_DESC_T(" row"), D_DESC_PL,
      D_DESC_END };
static const struct dj_desc_op dj_internal_db_desc_ops_rows_columns[] =
    { D_DESC_F(D_DB_DESC_ROWS_COLUMNS), D_DESC_T(" column"), D_DESC_PL,
      D_DESC_END };
#endif

static const struct dj_desc_unit dj_internal_db_desc_rows_units[] =
{
#if D_DESC_BUILT(LINE, STATE)
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_STATE,
                D_DESC_SLOT_CONDITION,
                D_DB_DESC_ROWS_IF_EMPTY,
                0u,
                dj_internal_db_desc_ops_empty),
#endif
    D_DESC_UNIT(D_DESC_RING_NAME,
                D_DESC_LAYER_TYPE,
                D_DESC_SLOT_NOUN,
                0u,
                0u,
                dj_internal_db_desc_ops_result),
#if D_DESC_BUILT(LINE, CONTENTS)
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_CONTENTS,
                D_DESC_SLOT_WITH,
                D_DB_DESC_ROWS_IF_ROWS,
                0u,
                dj_internal_db_desc_ops_rows),
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_CONTENTS,
                D_DESC_SLOT_WITH,
                D_DB_DESC_ROWS_IF_COLUMNS,
                0u,
                dj_internal_db_desc_ops_rows_columns),
#endif
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_UNITS

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_FACTS) )
static const struct dj_desc_field dj_internal_db_desc_rows_fields[] =
{
    D_DB_DESC_SEEN("column_count", "columns", D_DESC_LAYER_CONTENTS, 0u),
    D_DB_DESC_SEEN("row_count", "rows", D_DESC_LAYER_CONTENTS, 0u)
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_FACTS

const struct dj_desc_type dj_desc_type_dj_db_rows =
{
    "db_rows",
    "query result",
    D_DESC_UNITS_TABLE(dj_internal_db_desc_rows_units),
    D_DESC_FIELDS_TABLE(dj_internal_db_desc_rows_fields),
    d_internal_db_desc_rows_plan,
    d_internal_db_desc_rows_read,
    d_internal_db_desc_rows_contents
};

#endif  // D_DB_DESC_ROWS_BUILT

#endif  // D_INTERNAL_DESC_OF_DB


//==============================================================================
// 9.  LAYOUT
//==============================================================================

/*
d_desc_of_db_layout
  db's layout rows as this library was built: the header's table, compiled
with the library's knobs.
*/
size_t
d_desc_of_db_layout(
    const struct dj_desc_of_layout** _rows
)
{
    return d_desc_of_db_layout_here(_rows);
}
