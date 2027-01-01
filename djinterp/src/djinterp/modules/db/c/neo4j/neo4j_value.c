/*******************************************************************************
* djinterp [db]                                                    neo4j_value.c
*
* Implementation of neo4j_value.h.
*   Nothing here touches a connection, so it is the same in every build, the
* stubs included.
*   The calendar counts days by eras of 400 years, 146097 days each, which is
* how often the Gregorian calendar repeats; a year is taken to begin in March,
* so that a leap day falls at its end. An era is divided out before anything is
* added, so no count of days overflows.
*   A copy is made by one function run twice: once to add up the room, writing
* nowhere, and once to fill it.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/db/c/neo4j/neo4j_value.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.31
*******************************************************************************/
#include "../../../../../../inc/djinterp/modules/db/c/neo4j/neo4j_value.h"  // corresponding header
// std
#include <float.h>   // DBL_MANT_DIG
#include <stdlib.h>  // calloc, free, malloc
#include <string.h>  // memcmp, memcpy, memmove, memset, strcmp, strlen, strpbrk
// djinterp
#include "../../../../../../inc/djinterp/c/text/float_text.h"  // d_float_text_write_*
#include "../../../../../../inc/djinterp/modules/db/c/db_common.h"  // D_DB_*
#include "../../../../../../inc/djinterp/modules/db/c/neo4j/neo4j_common.h"  // D_NEO4J_LAYER_*
#include "../../../../../../inc/djinterp/modules/db/config/c/neo4j/cfg_neo4j_common.h"  // D_INTERNAL_NEO4J_DEPTH_MAX
#include "../db_internal.h"  // dj_internal_db_buffer
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // int64_t, uint64_t

#if defined(INT64_MAX)


//==============================================================================
// FILE-LOCAL DEFINITIONS
//==============================================================================

// SECONDS_A_DAY
//   constant: 24 hours; Neo4j's days have no leap seconds.
static const int64_t SECONDS_A_DAY = 86400;

// NANOSECONDS_A_SECOND
//   constant: a thousand million.
static const int64_t NANOSECONDS_A_SECOND = 1000000000;

// DAYS_AN_ERA
//   constant: the days in 400 years of the Gregorian calendar.
static const int64_t DAYS_AN_ERA = 146097;

// YEAR_MAX
//   constant: the furthest year, either way, whose days are counted; Neo4j's
// own end at 999999999.
static const int64_t YEAR_MAX = 10000000000000000;

// dj_internal_type_names
//   table: each type's name, by enum dj_neo4j_type, as Cypher's documentation
// and the server's own type names have it.
static const char* const dj_internal_type_names[] =
{
    "Null",         "Boolean",       "Integer",       "Float",
    "Bytes",        "String",        "List",          "Map",
    "Node",         "Relationship",  "Path",          "Date",
    "ZonedTime",    "LocalTime",     "ZonedDateTime", "LocalDateTime",
    "Duration",     "Point",         "Vector",        "UUID",
    "Unsupported"
};

// dj_internal_text
//   struct: a text being written; the first failure stays.
struct dj_internal_text
{
    struct dj_internal_db_buffer out;     // what is written
    int                          result;  // 0, or the first failure
};

// dj_internal_value_align
//   union: as aligned as anything a value points at.
union dj_internal_value_align
{
    int64_t integer;
    double  real;
    void*   pointer;
};

// dj_internal_copier
//   struct: a copy being measured, where `base` is NULL, or made.
struct dj_internal_copier
{
    unsigned char* base;  // the room; NULL while it is measured
    size_t         used;  // the bytes taken so far
    bool           full;  // more were asked for than a size can count
};

// dj_internal_twin
//   struct: a node or a relationship of a path being copied, and its copy.
struct dj_internal_twin
{
    const void* from;  // the original; NULL: the place is free
    const void* copy;  // NULL while the room is measured
};

// forward declarations
/**
 * @brief Writes a value.
 *
 * @param[in,out] _text   the text.
 * @param[in]     _value  the value.
 * @param[in]     _depth  the levels already open.
 */
static
void
d_internal_put_value(
    struct dj_internal_text*     _text,
    const struct dj_neo4j_value* _value,
    unsigned                     _depth
);

/**
 * @brief Copies a value, and what it points at into the copier's room.
 *
 * @param[in,out] _copier  the copier.
 * @param[in]     _from    the value.
 * @param[out]    _to      receives the copy; a place to throw away while the
 *                         room is measured.
 * @param[in]     _depth   the levels already open.
 * @return as d_neo4j_value_copy.
 */
static
int
d_internal_copy(
    struct dj_internal_copier*   _copier,
    const struct dj_neo4j_value* _from,
    struct dj_neo4j_value*       _to,
    unsigned                     _depth
);


//==============================================================================
// 3.  READING VALUES
//==============================================================================

// 3.1    Names
//------------------------------------------------------------------------------
/*
d_neo4j_type_name
  From the table.
*/
const char*
d_neo4j_type_name(
    enum dj_neo4j_type _type
)
{
    const size_t count = sizeof(dj_internal_type_names) /
                         sizeof(dj_internal_type_names[0]);

    return ((size_t)_type < count) ? dj_internal_type_names[_type]
                                   : "";
}

/*
d_neo4j_vector_type_size
  The size of the type the enum's comment names.
*/
size_t
d_neo4j_vector_type_size(
    enum dj_neo4j_vector_type _type
)
{
    switch (_type)
    {
        case D_NEO4J_VECTOR_INT8:
            return 1u;
        case D_NEO4J_VECTOR_INT16:
            return 2u;
        case D_NEO4J_VECTOR_INT32:
        case D_NEO4J_VECTOR_FLOAT32:
            return 4u;
        case D_NEO4J_VECTOR_INT64:
        case D_NEO4J_VECTOR_FLOAT64:
            return 8u;
        default:
            return 0u;
    }
}

// 3.2    Finding
//------------------------------------------------------------------------------
/*
d_neo4j_value_find
  From the end, so that the last of a name given twice is found.
*/
const struct dj_neo4j_value*
d_neo4j_value_find(
    const struct dj_neo4j_value* _value,
    const char*                  _key
)
{
    if ( (!_value) ||
         (!_key) )
    {
        return NULL;
    }

    const struct dj_neo4j_value* const map =
        (_value->type == D_NEO4J_TYPE_NODE)
            ? &_value->as.node->properties
        : (_value->type == D_NEO4J_TYPE_RELATIONSHIP)
            ? &_value->as.relationship->properties
            : _value;

    if (map->type != D_NEO4J_TYPE_MAP)
    {
        return NULL;
    }

    for (size_t i = map->size; i > 0u; --i)
    {
        if (strcmp(map->as.entries[i - 1u].key,
                   _key) == 0)
        {
            return &map->as.entries[i - 1u].value;
        }
    }

    return NULL;
}

// 3.3    Conversions
//------------------------------------------------------------------------------
/*
d_neo4j_value_to_bool
  A BOOLEAN alone.
*/
int
d_neo4j_value_to_bool(
    const struct dj_neo4j_value* _value,
    bool*                        _out
)
{
    if ( (!_value) ||
         (!_out) )
    {
        return D_DB_INVALID_ARGUMENT;
    }

    if (_value->type != D_NEO4J_TYPE_BOOLEAN)
    {
        return D_DB_MISMATCH;
    }

    *_out = _value->as.boolean;

    return 0;
}

/*
d_neo4j_value_to_int64
  A FLOAT converts where it is an integer already: its range is checked before
the conversion, which outside it is undefined, and the number compared after.
*/
int
d_neo4j_value_to_int64(
    const struct dj_neo4j_value* _value,
    int64_t*                     _out
)
{
    if ( (!_value) ||
         (!_out) )
    {
        return D_DB_INVALID_ARGUMENT;
    }

    if (_value->type == D_NEO4J_TYPE_INTEGER)
    {
        *_out = _value->as.integer;

        return 0;
    }

    if ( (_value->type != D_NEO4J_TYPE_FLOAT)            ||
         (!(_value->as.real >= -9223372036854775808.0))  ||
         (!(_value->as.real < 9223372036854775808.0)) )
    {
        return D_DB_MISMATCH;
    }

    const int64_t whole = (int64_t)_value->as.real;

    if ((double)whole != _value->as.real)
    {
        return D_DB_MISMATCH;
    }

    *_out = whole;

    return 0;
}

/*
d_neo4j_value_to_double
  An INTEGER converts where a double holds it: where its bits, without the
zeros below the lowest one, are no more than a double's. The double itself is
not asked, since a processor may hold it with more bits than it has.
*/
int
d_neo4j_value_to_double(
    const struct dj_neo4j_value* _value,
    double*                      _out
)
{
    if ( (!_value) ||
         (!_out) )
    {
        return D_DB_INVALID_ARGUMENT;
    }

    if (_value->type == D_NEO4J_TYPE_FLOAT)
    {
        *_out = _value->as.real;

        return 0;
    }

    if (_value->type != D_NEO4J_TYPE_INTEGER)
    {
        return D_DB_MISMATCH;
    }

    const int64_t whole = _value->as.integer;
    uint64_t      bits  = (whole < 0) ? (0u - (uint64_t)whole)
                                      : (uint64_t)whole;

    // the zeros below its lowest bit are the exponent's to say
    while ( (bits != 0u) &&
            ((bits & 1u) == 0u) )
    {
        bits >>= 1;
    }

    if ((bits >> DBL_MANT_DIG) != 0u)
    {
        return D_DB_MISMATCH;
    }

    *_out = (double)whole;

    return 0;
}

/*
d_neo4j_value_to_text
  A STRING alone; d_neo4j_value_format writes any value.
*/
int
d_neo4j_value_to_text(
    const struct dj_neo4j_value* _value,
    const char**                 _out
)
{
    if ( (!_value) ||
         (!_out) )
    {
        return D_DB_INVALID_ARGUMENT;
    }

    if (_value->type != D_NEO4J_TYPE_STRING)
    {
        return D_DB_MISMATCH;
    }

    *_out = _value->as.text;

    return 0;
}

// 3.4    Equality
//------------------------------------------------------------------------------
/**
 * @brief Whether two doubles are the same, a NaN being one of them.
 *
 * @param[in] _a  one.
 * @param[in] _b  the other.
 * @return `true` where they are.
 */
static
bool
d_internal_same_real(
    double _a,
    double _b
)
{
    return ( (_a == _b) ||
             ( (_a != _a) &&
               (_b != _b) ) );
}

/**
 * @brief Whether two texts that may be NULL are the same.
 *
 * @param[in] _a  one.
 * @param[in] _b  the other.
 * @return `true` where they are, two NULLs among them.
 */
static
bool
d_internal_same_text(
    const char* _a,
    const char* _b
)
{
    if ( (!_a) ||
         (!_b) )
    {
        return (_a == _b);
    }

    return (strcmp(_a,
                   _b) == 0);
}

/**
 * @brief Whether two times, places, or anything else without parts of its own
 *        type, both of one type, are equal.
 *
 * @param[in] _a  one value.
 * @param[in] _b  the other, of the same type and size.
 * @return `true` where they are.
 */
static
bool
d_internal_equal_plain(
    const struct dj_neo4j_value* _a,
    const struct dj_neo4j_value* _b
)
{
    switch (_a->type)
    {
        case D_NEO4J_TYPE_NULL:
            return true;
        case D_NEO4J_TYPE_BOOLEAN:
            return (_a->as.boolean == _b->as.boolean);
        case D_NEO4J_TYPE_INTEGER:
            return (_a->as.integer == _b->as.integer);
        case D_NEO4J_TYPE_FLOAT:
            return d_internal_same_real(_a->as.real,
                                        _b->as.real);
        case D_NEO4J_TYPE_DATE:
            return (_a->as.days == _b->as.days);
        case D_NEO4J_TYPE_TIME:
        case D_NEO4J_TYPE_LOCAL_TIME:
            return ( (_a->as.time.nanoseconds == _b->as.time.nanoseconds) &&
                     (_a->as.time.offset == _b->as.time.offset) );
        case D_NEO4J_TYPE_DATE_TIME:
        case D_NEO4J_TYPE_LOCAL_DATE_TIME:
            return ( (_a->as.date_time.seconds == _b->as.date_time.seconds)  &&
                     (_a->as.date_time.nanoseconds ==
                          _b->as.date_time.nanoseconds)                      &&
                     (_a->as.date_time.offset == _b->as.date_time.offset)    &&
                     (d_internal_same_text(_a->as.date_time.zone,
                                           _b->as.date_time.zone)) );
        case D_NEO4J_TYPE_DURATION:
            return ( (_a->as.duration.months == _b->as.duration.months)    &&
                     (_a->as.duration.days == _b->as.duration.days)        &&
                     (_a->as.duration.seconds == _b->as.duration.seconds)  &&
                     (_a->as.duration.nanoseconds ==
                          _b->as.duration.nanoseconds) );
        case D_NEO4J_TYPE_POINT:
            return ( (_a->as.point.srid == _b->as.point.srid)              &&
                     (_a->as.point.dimensions == _b->as.point.dimensions)  &&
                     (d_internal_same_real(_a->as.point.x,
                                           _b->as.point.x))                &&
                     (d_internal_same_real(_a->as.point.y,
                                           _b->as.point.y))                &&
                     (d_internal_same_real(_a->as.point.z,
                                           _b->as.point.z)) );
        case D_NEO4J_TYPE_UUID:
            return (memcmp(_a->as.uuid,
                           _b->as.uuid,
                           sizeof(_a->as.uuid)) == 0);
        default:
            return false;
    }
}

/**
 * @brief Whether two maps of one size are equal, whatever their order.
 *
 * @param[in] _a  one map.
 * @param[in] _b  the other.
 * @return `true` where each entry of the first is the second's too.
 *
 * An entry is looked for in its own place first: that is where it most often
 * is, and one of two under one name is found nowhere else.
 */
static
bool
d_internal_equal_maps(
    const struct dj_neo4j_value* _a,
    const struct dj_neo4j_value* _b
)
{
    for (size_t i = 0u; i < _a->size; ++i)
    {
        const struct dj_neo4j_entry* const entry = &_a->as.entries[i];
        const struct dj_neo4j_entry* const there = &_b->as.entries[i];
        const struct dj_neo4j_value* const other =
            (d_internal_same_text(entry->key,
                                  there->key))
                ? &there->value
                : d_neo4j_value_find(_b,
                                     entry->key);

        if ( (!other) ||
             (!d_neo4j_value_equal(&entry->value,
                                   other)) )
        {
            return false;
        }
    }

    return true;
}

/**
 * @brief Whether two paths are equal: the same nodes, joined by the same
 *        relationships.
 *
 * @param[in] _a  one path.
 * @param[in] _b  the other.
 * @return `true` where they are.
 */
static
bool
d_internal_equal_paths(
    const struct dj_neo4j_path* _a,
    const struct dj_neo4j_path* _b
)
{
    if ( (_a->length != _b->length) ||
         (strcmp(_a->nodes[0]->element_id,
                 _b->nodes[0]->element_id) != 0) )
    {
        return false;
    }

    for (size_t i = 0u; i < _a->length; ++i)
    {
        if ( (strcmp(_a->relationships[i]->element_id,
                     _b->relationships[i]->element_id) != 0) ||
             (strcmp(_a->nodes[i + 1u]->element_id,
                     _b->nodes[i + 1u]->element_id) != 0) )
        {
            return false;
        }
    }

    return true;
}

/*
d_neo4j_value_equal
  The type and the size first, then what the type holds.
*/
bool
d_neo4j_value_equal(
    const struct dj_neo4j_value* _a,
    const struct dj_neo4j_value* _b
)
{
    if ( (!_a) ||
         (!_b) )
    {
        return (_a == _b);
    }

    if ( (_a->type != _b->type) ||
         (_a->size != _b->size) )
    {
        return false;
    }

    switch (_a->type)
    {
        case D_NEO4J_TYPE_BYTES:
        case D_NEO4J_TYPE_STRING:
            return ( (_a->size == 0u) ||
                     (memcmp(_a->as.bytes,
                             _b->as.bytes,
                             _a->size) == 0) );
        case D_NEO4J_TYPE_VECTOR:
            return ( (_a->as.vector.type == _b->as.vector.type) &&
                     ( (_a->size == 0u) ||
                       (memcmp(_a->as.vector.data,
                               _b->as.vector.data,
                               _a->size *
                                   d_neo4j_vector_type_size(
                                       _a->as.vector.type)) == 0) ) );
        case D_NEO4J_TYPE_LIST:
            for (size_t i = 0u; i < _a->size; ++i)
            {
                if (!d_neo4j_value_equal(&_a->as.items[i],
                                         &_b->as.items[i]))
                {
                    return false;
                }
            }

            return true;
        case D_NEO4J_TYPE_MAP:
            return d_internal_equal_maps(_a,
                                         _b);
        case D_NEO4J_TYPE_NODE:
            return d_internal_same_text(_a->as.node->element_id,
                                        _b->as.node->element_id);
        case D_NEO4J_TYPE_RELATIONSHIP:
            return d_internal_same_text(_a->as.relationship->element_id,
                                        _b->as.relationship->element_id);
        case D_NEO4J_TYPE_PATH:
            return d_internal_equal_paths(_a->as.path,
                                          _b->as.path);
        case D_NEO4J_TYPE_UNSUPPORTED:
            return (_a->as.unsupported == _b->as.unsupported);
        default:
            return d_internal_equal_plain(_a,
                                          _b);
    }
}


//==============================================================================
// 4.  THE CALENDAR
//==============================================================================

// 4.1    Dates
//------------------------------------------------------------------------------
/**
 * @brief Divides toward minus infinity, so that the rest is never negative.
 *
 * @param[in]  _number   the number.
 * @param[in]  _divisor  the divisor, above 0.
 * @param[out] _rest     receives the rest, 0 to `_divisor` - 1.
 * @return the quotient.
 */
static
int64_t
d_internal_floor_divide(
    int64_t  _number,
    int64_t  _divisor,
    int64_t* _rest
)
{
    const int64_t quotient = _number / _divisor;
    const int64_t rest     = _number % _divisor;

    *_rest = (rest < 0) ? (rest + _divisor)
                        : rest;

    return (rest < 0) ? (quotient - 1)
                      : quotient;
}

/*
d_neo4j_days_from_date
  The year is taken from March, so its days before a month follow one line,
(153 * month + 2) / 5, and a leap day is the last. 719468 is the days from
0000-03-01 to 1970-01-01.
*/
int64_t
d_neo4j_days_from_date(
    int64_t _year,
    int     _month,
    int     _day
)
{
    int64_t month = 0;  // from March, 0 to 11
    int64_t year  = 0;  // of the era, 0 to 399

    // a year no calendar comes to
    _year = (_year > YEAR_MAX)    ? YEAR_MAX
            : (_year < -YEAR_MAX) ? -YEAR_MAX
                                  : _year;

    const int64_t march = _year + d_internal_floor_divide((int64_t)_month - 3,
                                                          12,
                                                          &month);
    const int64_t era   = d_internal_floor_divide(march,
                                                  400,
                                                  &year);
    const int64_t days  = (year * 365) + (year / 4) - (year / 100) +
                          (((153 * month) + 2) / 5);

    return (era * DAYS_AN_ERA) + days + ((int64_t)_day - 1) - 719468;
}

/*
d_neo4j_date_from_days
  The same line, walked back. The era is divided out of the days first, and only
then is 1970's place in it added.
*/
void
d_neo4j_date_from_days(
    int64_t  _days,
    int64_t* _year,
    int*     _month,
    int*     _day
)
{
    int64_t rest = 0;
    int64_t day  = 0;  // of the era, 0 to 146096

    const int64_t eras = d_internal_floor_divide(_days,
                                                 DAYS_AN_ERA,
                                                 &rest);
    const int64_t era  = eras + d_internal_floor_divide(rest + 719468,
                                                        DAYS_AN_ERA,
                                                        &day);
    const int64_t year = (day - (day / 1460) + (day / 36524) -
                          (day / 146096)) / 365;
    const int64_t past = day - ((year * 365) + (year / 4) - (year / 100));
    const int64_t from_march = ((5 * past) + 2) / 153;

    // January and February are the next year's
    if (_year)
    {
        *_year = (era * 400) + year + ((from_march >= 10) ? 1
                                                          : 0);
    }

    if (_month)
    {
        *_month = (int)((from_march < 10) ? (from_march + 3)
                                          : (from_march - 9));
    }

    if (_day)
    {
        *_day = (int)((past - (((153 * from_march) + 2) / 5)) + 1);
    }

    return;
}


//==============================================================================
// 5.  KEEPING AND WRITING
//==============================================================================

// 5.1    Copies
//------------------------------------------------------------------------------
/**
 * @brief Whether values of a type hold others, so that each is a level of the
 *        nesting D_CFG_NEO4J_DEPTH_MAX limits.
 *
 * @param[in] _type  the type.
 * @return `true` if they do.
 */
static
bool
d_internal_nests(
    enum dj_neo4j_type _type
)
{
    return ( (_type == D_NEO4J_TYPE_LIST)          ||
             (_type == D_NEO4J_TYPE_MAP)           ||
             (_type == D_NEO4J_TYPE_NODE)          ||
             (_type == D_NEO4J_TYPE_RELATIONSHIP)  ||
             (_type == D_NEO4J_TYPE_PATH) );
}

/**
 * @brief Takes room from a copier.
 *
 * @param[in,out] _copier  the copier.
 * @param[in]     _size    how many bytes.
 * @return the room, aligned for any of the values' types; `NULL` while it is
 *         only measured, and where the copier is full.
 */
static
void*
d_internal_copy_take(
    struct dj_internal_copier* _copier,
    size_t                     _size
)
{
    const size_t unit = sizeof(union dj_internal_value_align);
    const size_t at   = _copier->used;

    if (_size > (((size_t)-1) - (at + unit)))
    {
        _copier->full = true;

        return NULL;
    }

    _copier->used = at + (((_size + unit) - 1u) / unit * unit);

    return (_copier->base) ? (_copier->base + at)
                           : NULL;
}

/**
 * @brief Copies bytes, and a NUL after them.
 *
 * @param[in,out] _copier  the copier.
 * @param[in]     _bytes   the bytes; may be `NULL` when `_size` is 0.
 * @param[in]     _size    how many.
 * @return the copy; `NULL` while the room is only measured.
 */
static
char*
d_internal_copy_bytes(
    struct dj_internal_copier* _copier,
    const void*                _bytes,
    size_t                     _size
)
{
    char* const to = (char*)d_internal_copy_take(_copier,
                                                 _size + 1u);

    if (to)
    {
        if (_size != 0u)
        {
            memcpy(to,
                   _bytes,
                   _size);
        }

        to[_size] = '\0';
    }

    return to;
}

/**
 * @brief Copies a text that may be NULL.
 *
 * @param[in,out] _copier  the copier.
 * @param[in]     _text    the text.
 * @return the copy; `NULL` for `NULL`, and while the room is only measured.
 */
static
const char*
d_internal_copy_text(
    struct dj_internal_copier* _copier,
    const char*                _text
)
{
    return (_text) ? d_internal_copy_bytes(_copier,
                                           _text,
                                           strlen(_text))
                   : NULL;
}

/**
 * @brief Copies a node.
 *
 * @param[in,out] _copier  the copier.
 * @param[in]     _from    the node.
 * @param[out]    _copy    receives the copy; `NULL` while the room is measured.
 * @param[in]     _depth   the levels already open.
 * @return as d_neo4j_value_copy.
 */
static
int
d_internal_copy_node(
    struct dj_internal_copier*   _copier,
    const struct dj_neo4j_node*  _from,
    const struct dj_neo4j_node** _copy,
    unsigned                     _depth
)
{
    struct dj_neo4j_node  aside;  // filled before it is read
    struct dj_neo4j_node* made =
        (struct dj_neo4j_node*)d_internal_copy_take(_copier,
                                                    sizeof(*made));
    const char** const labels = (const char**)d_internal_copy_take(
        _copier,
        _from->label_count * sizeof(*labels));

    *_copy = made;
    made   = (made) ? made
                    : &aside;

    for (size_t i = 0u; i < _from->label_count; ++i)
    {
        const char* const label = d_internal_copy_text(_copier,
                                                       _from->labels[i]);

        if (labels)
        {
            labels[i] = label;
        }
    }

    made->id          = _from->id;
    made->element_id  = d_internal_copy_text(_copier,
                                             _from->element_id);
    made->label_count = _from->label_count;
    made->labels      = (_from->label_count == 0u) ? NULL
                                                   : labels;

    return d_internal_copy(_copier,
                           &_from->properties,
                           &made->properties,
                           _depth);
}

/**
 * @brief Copies a relationship.
 *
 * @param[in,out] _copier  the copier.
 * @param[in]     _from    the relationship.
 * @param[out]    _copy    receives the copy; `NULL` while the room is measured.
 * @param[in]     _depth   the levels already open.
 * @return as d_neo4j_value_copy.
 */
static
int
d_internal_copy_relationship(
    struct dj_internal_copier*           _copier,
    const struct dj_neo4j_relationship*  _from,
    const struct dj_neo4j_relationship** _copy,
    unsigned                             _depth
)
{
    struct dj_neo4j_relationship  aside;  // filled before it is read
    struct dj_neo4j_relationship* made =
        (struct dj_neo4j_relationship*)d_internal_copy_take(_copier,
                                                            sizeof(*made));

    *_copy = made;
    made   = (made) ? made
                    : &aside;

    made->id               = _from->id;
    made->start_id         = _from->start_id;
    made->end_id           = _from->end_id;
    made->element_id       = d_internal_copy_text(_copier,
                                                  _from->element_id);
    made->start_element_id = d_internal_copy_text(_copier,
                                                  _from->start_element_id);
    made->end_element_id   = d_internal_copy_text(_copier,
                                                  _from->end_element_id);
    made->type             = d_internal_copy_text(_copier,
                                                  _from->type);

    return d_internal_copy(_copier,
                           &_from->properties,
                           &made->properties,
                           _depth);
}

/**
 * @brief Makes the places for what a path is of.
 *
 * @param[in]  _things  the most there can be to place.
 * @param[out] _count   receives how many places there are: a power of two, more
 *                      than twice the things.
 * @return the places, free, for free; `NULL` when memory runs out.
 */
static
struct dj_internal_twin*
d_internal_make_twins(
    size_t  _things,
    size_t* _count
)
{
    size_t count = 4u;

    while ((count / 2u) <= _things)
    {
        count *= 2u;
    }

    *_count = count;

    return (struct dj_internal_twin*)calloc(count,
                                            sizeof(struct dj_internal_twin));
}

/**
 * @brief Finds the place of a node or a relationship.
 *
 * @param[in] _twins  the places.
 * @param[in] _count  how many.
 * @param[in] _from   the original.
 * @return its place, or, for one not placed yet, a free one.
 *
 * It begins at the place the original's address gives, and some place is always
 * free, so the search ends.
 */
static
struct dj_internal_twin*
d_internal_find_twin(
    struct dj_internal_twin* _twins,
    size_t                   _count,
    const void*              _from
)
{
    size_t at = ((size_t)_from >> 4) & (_count - 1u);

    while ( (_twins[at].from) &&
            (_twins[at].from != _from) )
    {
        at = (at + 1u) & (_count - 1u);
    }

    return &_twins[at];
}

/**
 * @brief Copies a path, and each node and relationship once, however often it
 *        is walked.
 *
 * @param[in,out] _copier  the copier.
 * @param[in]     _from    the path.
 * @param[out]    _copy    receives the copy; `NULL` while the room is measured.
 * @param[in]     _depth   the levels already open, the path among them.
 * @return as d_neo4j_value_copy.
 *
 * A path names a node by a number, so a few bytes a step walk it any number of
 * times: copied each time, a small message could ask for all the memory.
 */
static
int
d_internal_copy_path(
    struct dj_internal_copier*   _copier,
    const struct dj_neo4j_path*  _from,
    const struct dj_neo4j_path** _copy,
    unsigned                     _depth
)
{
    const size_t                   length = _from->length;
    size_t                         count  = 0u;
    int                            result = 0;
    struct dj_internal_twin* const twins  =
        d_internal_make_twins((2u * length) + 1u,
                              &count);
    struct dj_neo4j_path* const made =
        (struct dj_neo4j_path*)d_internal_copy_take(_copier,
                                                    sizeof(*made));
    const struct dj_neo4j_node** const nodes =
        (const struct dj_neo4j_node**)d_internal_copy_take(
                                          _copier,
                                          (length + 1u) * sizeof(*nodes));
    const struct dj_neo4j_relationship** const links =
        (const struct dj_neo4j_relationship**)d_internal_copy_take(
                                                  _copier,
                                                  length * sizeof(*links));

    if (!twins)
    {
        return D_NEO4J_LAYER_NO_MEMORY;
    }

    for (size_t i = 0u;
         ( (i <= length) &&
           (result == 0) );
         ++i)
    {
        struct dj_internal_twin* const twin =
            d_internal_find_twin(twins,
                                 count,
                                 _from->nodes[i]);

        if (!twin->from)
        {
            const struct dj_neo4j_node* node = NULL;

            result     = d_internal_copy_node(_copier,
                                              _from->nodes[i],
                                              &node,
                                              _depth + 1u);
            twin->from = _from->nodes[i];
            twin->copy = node;
        }

        if (nodes)
        {
            nodes[i] = (const struct dj_neo4j_node*)twin->copy;
        }
    }

    for (size_t i = 0u;
         ( (i < length) &&
           (result == 0) );
         ++i)
    {
        struct dj_internal_twin* const twin =
            d_internal_find_twin(twins,
                                 count,
                                 _from->relationships[i]);

        if (!twin->from)
        {
            const struct dj_neo4j_relationship* link = NULL;

            result     = d_internal_copy_relationship(_copier,
                                                      _from->relationships[i],
                                                      &link,
                                                      _depth + 1u);
            twin->from = _from->relationships[i];
            twin->copy = link;
        }

        if (links)
        {
            links[i] = (const struct dj_neo4j_relationship*)twin->copy;
        }
    }

    if (made)
    {
        made->length        = length;
        made->nodes         = nodes;
        made->relationships = (length == 0u) ? NULL
                                             : links;
    }

    free(twins);
    *_copy = made;

    return result;
}

/**
 * @brief Copies a list's items, or a map's entries.
 *
 * @param[in,out] _copier  the copier.
 * @param[in]     _from    the list or the map.
 * @param[out]    _to      receives the copy.
 * @param[in]     _depth   the levels already open, this one among them.
 * @return as d_neo4j_value_copy.
 */
static
int
d_internal_copy_collection(
    struct dj_internal_copier*   _copier,
    const struct dj_neo4j_value* _from,
    struct dj_neo4j_value*       _to,
    unsigned                     _depth
)
{
    const bool map = (_from->type == D_NEO4J_TYPE_MAP);
    void* const room = d_internal_copy_take(
        _copier,
        _from->size * ((map) ? sizeof(struct dj_neo4j_entry)
                             : sizeof(struct dj_neo4j_value)));
    struct dj_neo4j_entry* const entries = (map) ? (struct dj_neo4j_entry*)room
                                                 : NULL;
    struct dj_neo4j_value* const items   = (map) ? NULL
                                                 : (struct dj_neo4j_value*)room;
    int result = 0;

    for (size_t i = 0u;
         ( (i < _from->size) &&
           (result == 0) );
         ++i)
    {
        struct dj_neo4j_entry        aside;  // filled before it is read
        struct dj_neo4j_entry* const entry = (entries) ? &entries[i]
                                                       : &aside;

        if (map)
        {
            entry->key = d_internal_copy_text(_copier,
                                              _from->as.entries[i].key);
            result     = d_internal_copy(_copier,
                                         &_from->as.entries[i].value,
                                         &entry->value,
                                         _depth);
        }
        else
        {
            result = d_internal_copy(_copier,
                                     &_from->as.items[i],
                                     (items) ? &items[i]
                                             : &aside.value,
                                     _depth);
        }
    }

    if (map)
    {
        _to->as.entries = entries;
    }
    else
    {
        _to->as.items = items;
    }

    return result;
}

/**
 * @brief Copies what a server could not send.
 *
 * @param[in,out] _copier  the copier.
 * @param[in]     _from    it.
 * @return the copy; `NULL` while the room is measured.
 */
static
const struct dj_neo4j_unsupported*
d_internal_copy_unsupported(
    struct dj_internal_copier*         _copier,
    const struct dj_neo4j_unsupported* _from
)
{
    struct dj_neo4j_unsupported* const made =
        (struct dj_neo4j_unsupported*)d_internal_copy_take(_copier,
                                                           sizeof(*made));
    const char* const name    = d_internal_copy_text(_copier,
                                                     _from->name);
    const char* const message = d_internal_copy_text(_copier,
                                                     _from->message);

    if (made)
    {
        *made         = *_from;
        made->name    = name;
        made->message = message;
    }

    return made;
}

/*
d_internal_copy
  The value itself first, which is all there is to one that points at nothing.
*/
static
int
d_internal_copy(
    struct dj_internal_copier*   _copier,
    const struct dj_neo4j_value* _from,
    struct dj_neo4j_value*       _to,
    unsigned                     _depth
)
{
    if ( (d_internal_nests(_from->type)) &&
         (_depth >= D_INTERNAL_NEO4J_DEPTH_MAX) )
    {
        return D_NEO4J_LAYER_TOO_DEEP;
    }

    *_to = *_from;

    switch (_from->type)
    {
        case D_NEO4J_TYPE_BYTES:
            _to->as.bytes = d_internal_copy_bytes(_copier,
                                                  _from->as.bytes,
                                                  _from->size);
            break;
        case D_NEO4J_TYPE_STRING:
            _to->as.text = d_internal_copy_bytes(_copier,
                                                 _from->as.text,
                                                 _from->size);
            break;
        case D_NEO4J_TYPE_VECTOR:
            _to->as.vector.data = d_internal_copy_bytes(
                _copier,
                _from->as.vector.data,
                _from->size * d_neo4j_vector_type_size(_from->as.vector.type));
            break;
        case D_NEO4J_TYPE_DATE_TIME:
            _to->as.date_time.zone =
                d_internal_copy_text(_copier,
                                     _from->as.date_time.zone);
            break;
        case D_NEO4J_TYPE_UNSUPPORTED:
            _to->as.unsupported =
                d_internal_copy_unsupported(_copier,
                                            _from->as.unsupported);
            break;
        case D_NEO4J_TYPE_LIST:
        case D_NEO4J_TYPE_MAP:
            return d_internal_copy_collection(_copier,
                                              _from,
                                              _to,
                                              _depth + 1u);
        case D_NEO4J_TYPE_NODE:
            return d_internal_copy_node(_copier,
                                        _from->as.node,
                                        &_to->as.node,
                                        _depth + 1u);
        case D_NEO4J_TYPE_RELATIONSHIP:
            return d_internal_copy_relationship(_copier,
                                                _from->as.relationship,
                                                &_to->as.relationship,
                                                _depth + 1u);
        case D_NEO4J_TYPE_PATH:
            return d_internal_copy_path(_copier,
                                        _from->as.path,
                                        &_to->as.path,
                                        _depth + 1u);
        default:
            // what is whole in the value, or no type at all
            return (d_neo4j_type_name(_from->type)[0] == '\0')
                       ? D_DB_INVALID_ARGUMENT
                       : 0;
    }

    return 0;
}

/*
d_neo4j_value_copy
  The first run adds up the room, the second fills it, and could still fail for
the places of a path. The copy itself is at the room's start, so that freeing it
frees everything.
*/
int
d_neo4j_value_copy(
    const struct dj_neo4j_value* _value,
    struct dj_neo4j_value**      _copy
)
{
    if ( (!_value) ||
         (!_copy) )
    {
        return D_DB_INVALID_ARGUMENT;
    }

    struct dj_internal_copier copier = { NULL, 0u, false };
    struct dj_neo4j_value     aside;  // filled before it is read

    (void)d_internal_copy_take(&copier,
                               sizeof(aside));

    int result = d_internal_copy(&copier,
                                 _value,
                                 &aside,
                                 0u);

    if (result != 0)
    {
        return result;
    }

    copier.base = (copier.full) ? NULL
                                : (unsigned char*)malloc(copier.used);
    copier.used = 0u;

    if (!copier.base)
    {
        return D_NEO4J_LAYER_NO_MEMORY;
    }

    struct dj_neo4j_value* const made =
        (struct dj_neo4j_value*)d_internal_copy_take(&copier,
                                                     sizeof(*made));

    result = d_internal_copy(&copier,
                             _value,
                             made,
                             0u);

    if (result != 0)
    {
        free(made);

        return result;
    }

    *_copy = made;

    return 0;
}

// 5.2    Text
//------------------------------------------------------------------------------
/**
 * @brief Appends bytes to a text, unless it has failed.
 *
 * @param[in,out] _text   the text.
 * @param[in]     _bytes  the bytes.
 * @param[in]     _size   how many.
 *
 * A path's text has each node as often as it is walked, so a small message can
 * ask for one without end. None grows longer than a message may be.
 */
static
void
d_internal_put(
    struct dj_internal_text* _text,
    const char*              _bytes,
    size_t                   _size
)
{
    // the first failure stays
    if (_text->result != 0)
    {
        return;
    }

    if (_size > (D_INTERNAL_NEO4J_MESSAGE_MAX - _text->out.length))
    {
        _text->result = D_NEO4J_LAYER_TOO_LARGE;
    }
    else if (!d_internal_db_buffer_append(&_text->out,
                                          _bytes,
                                          _size))
    {
        _text->result = D_NEO4J_LAYER_NO_MEMORY;
    }

    return;
}

/**
 * @brief Appends a text up to its NUL.
 *
 * @param[in,out] _text   the text.
 * @param[in]     _words  what to append.
 */
static
void
d_internal_put_words(
    struct dj_internal_text* _text,
    const char*              _words
)
{
    d_internal_put(_text,
                   _words,
                   strlen(_words));

    return;
}

/**
 * @brief Appends a number in decimal, zeros before it up to a width.
 *
 * @param[in,out] _text    the text.
 * @param[in]     _number  the number.
 * @param[in]     _width   the fewest digits.
 */
static
void
d_internal_put_digits(
    struct dj_internal_text* _text,
    uint64_t                 _number,
    unsigned                 _width
)
{
    char   digits[32];  // filled before it is read, from its end
    size_t at = sizeof(digits);

    do
    {
        digits[--at] = (char)('0' + (int)(_number % 10u));
        _number /= 10u;
    }
    while ( (_number != 0u) ||
            ((sizeof(digits) - at) < _width) );

    d_internal_put(_text,
                   digits + at,
                   sizeof(digits) - at);

    return;
}

/**
 * @brief Appends a signed number in decimal.
 *
 * @param[in,out] _text    the text.
 * @param[in]     _number  the number.
 *
 * Its size is taken in unsigned arithmetic, where the smallest has one too.
 */
static
void
d_internal_put_integer(
    struct dj_internal_text* _text,
    int64_t                  _number
)
{
    if (_number < 0)
    {
        d_internal_put_words(_text,
                             "-");
    }

    d_internal_put_digits(_text,
                          (_number < 0) ? (0u - (uint64_t)_number)
                                        : (uint64_t)_number,
                          1u);

    return;
}

/**
 * @brief Appends a floating-point number's digits, with a point where an
 *        integer would have none, so that it reads back as one.
 *
 * @param[in,out] _text    the text.
 * @param[in]     _digits  what d_float_text_write_* wrote.
 */
static
void
d_internal_put_real_digits(
    struct dj_internal_text* _text,
    const char*              _digits
)
{
    d_internal_put_words(_text,
                         _digits);

    if (strpbrk(_digits,
                ".eE") == NULL)
    {
        d_internal_put_words(_text,
                             ".0");
    }

    return;
}

/**
 * @brief Appends a double in the fewest digits that read back as it; NaN and
 *        the infinities as Neo4j writes them, in quotes, since JSON has none.
 *
 * @param[in,out] _text   the text.
 * @param[in]     _value  the number.
 */
static
void
d_internal_put_real(
    struct dj_internal_text* _text,
    double                   _value
)
{
    char digits[D_FLOAT_TEXT_MAX];  // filled before it is read

    // neither NaN nor an infinity less itself is 0
    if (!((_value - _value) == 0.0))
    {
        d_internal_put_words(_text,
                             (_value != _value) ? "\"NaN\""
                             : (_value > 0.0)   ? "\"Infinity\""
                                                : "\"-Infinity\"");

        return;
    }

    (void)d_float_text_write_double(_value,
                                    0,
                                    digits);
    d_internal_put_real_digits(_text,
                               digits);

    return;
}

/**
 * @brief Appends a text in JSON's quotes, what JSON may not hold escaped.
 *
 * @param[in,out] _text   the text.
 * @param[in]     _bytes  the text to quote.
 * @param[in]     _size   its length.
 */
static
void
d_internal_put_quoted(
    struct dj_internal_text* _text,
    const char*              _bytes,
    size_t                   _size
)
{
    static const char HEX[] = "0123456789abcdef";
    size_t            from  = 0u;

    d_internal_put_words(_text,
                         "\"");

    for (size_t i = 0u; i < _size; ++i)
    {
        const unsigned char c = (unsigned char)_bytes[i];

        if ( (c >= 0x20u)               &&
             (c != (unsigned char)'"')  &&
             (c != (unsigned char)'\\') )
        {
            continue;
        }

        // what stood before it, and then it, escaped
        char escape[6] = { '\\', 'u', '0', '0', HEX[c >> 4], HEX[c & 0x0Fu] };

        d_internal_put(_text,
                       _bytes + from,
                       i - from);
        from = i + 1u;

        if (c >= 0x20u)
        {
            escape[1] = (char)c;
            d_internal_put(_text,
                           escape,
                           2u);
        }
        else
        {
            d_internal_put(_text,
                           escape,
                           sizeof(escape));
        }
    }

    d_internal_put(_text,
                   _bytes + from,
                   _size - from);
    d_internal_put_words(_text,
                         "\"");

    return;
}

/**
 * @brief Appends bytes as base64, in quotes.
 *
 * @param[in,out] _text   the text.
 * @param[in]     _bytes  the bytes.
 * @param[in]     _size   how many.
 */
static
void
d_internal_put_base64(
    struct dj_internal_text* _text,
    const unsigned char*     _bytes,
    size_t                   _size
)
{
    static const char DIGITS[] =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

    d_internal_put_words(_text,
                         "\"");

    // three bytes are four digits, and what is missing of them is '='
    for (size_t i = 0u; i < _size; i += 3u)
    {
        const size_t   left = _size - i;
        const unsigned bits =
            ((unsigned)_bytes[i] << 16) |
            ((left > 1u) ? ((unsigned)_bytes[i + 1u] << 8)
                         : 0u) |
            ((left > 2u) ? (unsigned)_bytes[i + 2u]
                         : 0u);
        const char digits[4] =
        {
            DIGITS[(bits >> 18) & 0x3Fu],
            DIGITS[(bits >> 12) & 0x3Fu],
            (left > 1u) ? DIGITS[(bits >> 6) & 0x3Fu]
                        : '=',
            (left > 2u) ? DIGITS[bits & 0x3Fu]
                        : '='
        };

        d_internal_put(_text,
                       digits,
                       sizeof(digits));
    }

    d_internal_put_words(_text,
                         "\"");

    return;
}

/**
 * @brief Appends a date, as ISO 8601 has it: a year past 9999 has a sign.
 *
 * @param[in,out] _text  the text.
 * @param[in]     _days  days since 1970-01-01.
 */
static
void
d_internal_put_date(
    struct dj_internal_text* _text,
    int64_t                  _days
)
{
    int64_t year  = 0;
    int     month = 0;
    int     day   = 0;

    d_neo4j_date_from_days(_days,
                           &year,
                           &month,
                           &day);

    if ( (year < 0) ||
         (year > 9999) )
    {
        d_internal_put_words(_text,
                             (year < 0) ? "-"
                                        : "+");
    }

    d_internal_put_digits(_text,
                          (uint64_t)((year < 0) ? -year
                                                : year),
                          4u);
    d_internal_put_words(_text,
                         "-");
    d_internal_put_digits(_text,
                          (uint64_t)month,
                          2u);
    d_internal_put_words(_text,
                         "-");
    d_internal_put_digits(_text,
                          (uint64_t)day,
                          2u);

    return;
}

/**
 * @brief Appends a fraction of a second, where there is one, without the zeros
 *        at its end.
 *
 * @param[in,out] _text         the text.
 * @param[in]     _nanoseconds  the fraction, 0 to 999999999.
 */
static
void
d_internal_put_fraction(
    struct dj_internal_text* _text,
    int64_t                  _nanoseconds
)
{
    unsigned width = 9u;

    if (_nanoseconds <= 0)
    {
        return;
    }

    while ((_nanoseconds % 10) == 0)
    {
        _nanoseconds /= 10;
        --width;
    }

    d_internal_put_words(_text,
                         ".");
    d_internal_put_digits(_text,
                          (uint64_t)_nanoseconds,
                          width);

    return;
}

/**
 * @brief Appends a time of day.
 *
 * @param[in,out] _text         the text.
 * @param[in]     _seconds      since midnight, 0 to 86399.
 * @param[in]     _nanoseconds  the fraction.
 */
static
void
d_internal_put_clock(
    struct dj_internal_text* _text,
    int64_t                  _seconds,
    int64_t                  _nanoseconds
)
{
    d_internal_put_digits(_text,
                          (uint64_t)(_seconds / 3600),
                          2u);
    d_internal_put_words(_text,
                         ":");
    d_internal_put_digits(_text,
                          (uint64_t)((_seconds / 60) % 60),
                          2u);
    d_internal_put_words(_text,
                         ":");
    d_internal_put_digits(_text,
                          (uint64_t)(_seconds % 60),
                          2u);
    d_internal_put_fraction(_text,
                            _nanoseconds);

    return;
}

/**
 * @brief Appends an offset from UTC: Z, or a sign, hours, minutes, and seconds
 *        where it has any.
 *
 * @param[in,out] _text    the text.
 * @param[in]     _offset  the seconds east of UTC.
 */
static
void
d_internal_put_offset(
    struct dj_internal_text* _text,
    int32_t                  _offset
)
{
    const int64_t size = (_offset < 0) ? -(int64_t)_offset
                                       : (int64_t)_offset;

    if (_offset == 0)
    {
        d_internal_put_words(_text,
                             "Z");

        return;
    }

    d_internal_put_words(_text,
                         (_offset < 0) ? "-"
                                       : "+");
    d_internal_put_digits(_text,
                          (uint64_t)(size / 3600),
                          2u);
    d_internal_put_words(_text,
                         ":");
    d_internal_put_digits(_text,
                          (uint64_t)((size / 60) % 60),
                          2u);

    if ((size % 60) != 0)
    {
        d_internal_put_words(_text,
                             ":");
        d_internal_put_digits(_text,
                              (uint64_t)(size % 60),
                              2u);
    }

    return;
}

/**
 * @brief Appends a date and a time, at its offset, or, in a zone, in UTC with
 *        the zone's name after it: what a zone's clock showed, the server alone
 *        knows.
 *
 * @param[in,out] _text   the text.
 * @param[in]     _value  a DATE_TIME or a LOCAL_DATE_TIME.
 *
 * The days are divided out of the seconds before the offset is added, so that
 * the sum cannot overflow.
 */
static
void
d_internal_put_date_time(
    struct dj_internal_text*     _text,
    const struct dj_neo4j_value* _value
)
{
    const struct dj_neo4j_date_time* const time = &_value->as.date_time;
    int64_t rest  = 0;
    int64_t clock = 0;

    const int64_t days = d_internal_floor_divide(time->seconds,
                                                 SECONDS_A_DAY,
                                                 &rest);
    const int64_t more = d_internal_floor_divide(rest + time->offset,
                                                 SECONDS_A_DAY,
                                                 &clock);

    d_internal_put_date(_text,
                        days + more);
    d_internal_put_words(_text,
                         "T");
    d_internal_put_clock(_text,
                         clock,
                         time->nanoseconds);

    if (_value->type == D_NEO4J_TYPE_LOCAL_DATE_TIME)
    {
        return;
    }

    d_internal_put_offset(_text,
                          time->offset);

    if (time->zone)
    {
        d_internal_put_words(_text,
                             "[");
        d_internal_put_words(_text,
                             time->zone);
        d_internal_put_words(_text,
                             "]");
    }

    return;
}

/**
 * @brief Appends one part of a duration, unless it is 0.
 *
 * @param[in,out] _text    the text.
 * @param[in]     _number  the part.
 * @param[in]     _letter  what it counts.
 */
static
void
d_internal_put_part(
    struct dj_internal_text* _text,
    int64_t                  _number,
    const char*              _letter
)
{
    if (_number != 0)
    {
        d_internal_put_integer(_text,
                               _number);
        d_internal_put_words(_text,
                             _letter);
    }

    return;
}

/**
 * @brief Appends a duration, each part with its own sign: P1Y2M3DT4H5M6.7S.
 *
 * @param[in,out] _text      the text.
 * @param[in]     _duration  the duration.
 *
 * The nanoseconds count forward even from a negative number of seconds, so -1
 * and 500000000 is half a second back: the two are first brought to one sign.
 */
static
void
d_internal_put_duration(
    struct dj_internal_text*        _text,
    const struct dj_neo4j_duration* _duration
)
{
    const bool    back    = (_duration->seconds < 0);
    const bool    split   = ( (back) &&
                              (_duration->nanoseconds > 0) );
    const int64_t seconds = _duration->seconds + ((split) ? 1
                                                          : 0);
    const int64_t rest    = (split)
                                ? (NANOSECONDS_A_SECOND -
                                   _duration->nanoseconds)
                                : _duration->nanoseconds;

    d_internal_put_words(_text,
                         "P");
    d_internal_put_part(_text,
                        _duration->months / 12,
                        "Y");
    d_internal_put_part(_text,
                        _duration->months % 12,
                        "M");
    d_internal_put_part(_text,
                        _duration->days,
                        "D");

    // nothing but a P is no duration: an empty one is PT0S
    if ( (seconds != 0)  ||
         (rest != 0)     ||
         ( (_duration->months == 0) &&
           (_duration->days == 0) ) )
    {
        d_internal_put_words(_text,
                             "T");
        d_internal_put_part(_text,
                            seconds / 3600,
                            "H");
        d_internal_put_part(_text,
                            (seconds / 60) % 60,
                            "M");
    }

    if ( ((seconds % 60) != 0)  ||
         (rest != 0)            ||
         ( (_duration->months == 0)  &&
           (_duration->days == 0)    &&
           (seconds == 0) ) )
    {
        if ( (back) &&
             ((seconds % 60) == 0) )
        {
            d_internal_put_words(_text,
                                 "-");
        }

        d_internal_put_integer(_text,
                               seconds % 60);
        d_internal_put_fraction(_text,
                                rest);
        d_internal_put_words(_text,
                             "S");
    }

    return;
}

/**
 * @brief Appends a point as WKT, its SRID before it.
 *
 * @param[in,out] _text   the text.
 * @param[in]     _point  the point.
 */
static
void
d_internal_put_point(
    struct dj_internal_text*     _text,
    const struct dj_neo4j_point* _point
)
{
    const bool solid = (_point->dimensions == 3u);

    d_internal_put_words(_text,
                         "SRID=");
    d_internal_put_integer(_text,
                           _point->srid);
    d_internal_put_words(_text,
                         (solid) ? ";POINT Z ("
                                 : ";POINT (");
    d_internal_put_real(_text,
                        _point->x);
    d_internal_put_words(_text,
                         " ");
    d_internal_put_real(_text,
                        _point->y);

    if (solid)
    {
        d_internal_put_words(_text,
                             " ");
        d_internal_put_real(_text,
                            _point->z);
    }

    d_internal_put_words(_text,
                         ")");

    return;
}

/**
 * @brief Appends a vector as a list of its numbers.
 *
 * @param[in,out] _text   the text.
 * @param[in]     _value  the vector.
 */
static
void
d_internal_put_vector(
    struct dj_internal_text*     _text,
    const struct dj_neo4j_value* _value
)
{
    const enum dj_neo4j_vector_type type = _value->as.vector.type;
    const size_t                    size = d_neo4j_vector_type_size(type);
    const unsigned char* const      data =
        (const unsigned char*)_value->as.vector.data;

    d_internal_put_words(_text,
                         "[");

    for (size_t i = 0u; i < _value->size; ++i)
    {
        int8_t  one   = 0;
        int16_t two   = 0;
        int32_t four  = 0;
        int64_t eight = 0;
        float   small = 0.0f;
        double  large = 0.0;
        char    digits[D_FLOAT_TEXT_MAX];  // filled before it is read

        d_internal_put_words(_text,
                             (i == 0u) ? ""
                                       : ",");

        switch (type)
        {
            case D_NEO4J_VECTOR_FLOAT32:
                memcpy(&small,
                       data + (i * size),
                       size);
                (void)d_float_text_write_float(small,
                                               0,
                                               digits);
                d_internal_put_real_digits(_text,
                                           digits);
                break;
            case D_NEO4J_VECTOR_FLOAT64:
                memcpy(&large,
                       data + (i * size),
                       size);
                d_internal_put_real(_text,
                                    large);
                break;
            case D_NEO4J_VECTOR_INT8:
                memcpy(&one,
                       data + i,
                       size);
                d_internal_put_integer(_text,
                                       one);
                break;
            case D_NEO4J_VECTOR_INT16:
                memcpy(&two,
                       data + (i * size),
                       size);
                d_internal_put_integer(_text,
                                       two);
                break;
            case D_NEO4J_VECTOR_INT32:
                memcpy(&four,
                       data + (i * size),
                       size);
                d_internal_put_integer(_text,
                                       four);
                break;
            default:
                memcpy(&eight,
                       data + (i * size),
                       size);
                d_internal_put_integer(_text,
                                       eight);
                break;
        }
    }

    d_internal_put_words(_text,
                         "]");

    return;
}

/**
 * @brief Appends a UUID in its written form.
 *
 * @param[in,out] _text  the text.
 * @param[in]     _uuid  its 16 bytes.
 */
static
void
d_internal_put_uuid(
    struct dj_internal_text* _text,
    const unsigned char      _uuid[16]
)
{
    static const char HEX[] = "0123456789abcdef";

    for (size_t i = 0u; i < 16u; ++i)
    {
        const char digits[2] = { HEX[_uuid[i] >> 4], HEX[_uuid[i] & 0x0Fu] };

        // after 4, 6, 8 and 10 bytes
        if ( (i == 4u)  ||
             (i == 6u)  ||
             (i == 8u)  ||
             (i == 10u) )
        {
            d_internal_put_words(_text,
                                 "-");
        }

        d_internal_put(_text,
                       digits,
                       sizeof(digits));
    }

    return;
}

/**
 * @brief Appends a name and a text of a JSON object's.
 *
 * @param[in,out] _text   the text.
 * @param[in]     _name   what stands before it: {"name": or ,"name":.
 * @param[in]     _value  the text; `NULL` writes null.
 */
static
void
d_internal_put_member(
    struct dj_internal_text* _text,
    const char*              _name,
    const char*              _value
)
{
    d_internal_put_words(_text,
                         _name);

    if (_value)
    {
        d_internal_put_quoted(_text,
                              _value,
                              strlen(_value));
    }
    else
    {
        d_internal_put_words(_text,
                             "null");
    }

    return;
}

/**
 * @brief Appends a node as an object.
 *
 * @param[in,out] _text   the text.
 * @param[in]     _node   the node.
 * @param[in]     _depth  the levels already open.
 */
static
void
d_internal_put_node(
    struct dj_internal_text*    _text,
    const struct dj_neo4j_node* _node,
    unsigned                    _depth
)
{
    d_internal_put_member(_text,
                          "{\"elementId\":",
                          _node->element_id);
    d_internal_put_words(_text,
                         ",\"labels\":[");

    for (size_t i = 0u; i < _node->label_count; ++i)
    {
        d_internal_put_member(_text,
                              (i == 0u) ? ""
                                        : ",",
                              _node->labels[i]);
    }

    d_internal_put_words(_text,
                         "],\"properties\":");
    d_internal_put_value(_text,
                         &_node->properties,
                         _depth);
    d_internal_put_words(_text,
                         "}");

    return;
}

/**
 * @brief Appends a relationship as an object.
 *
 * @param[in,out] _text   the text.
 * @param[in]     _link   the relationship.
 * @param[in]     _depth  the levels already open.
 */
static
void
d_internal_put_relationship(
    struct dj_internal_text*            _text,
    const struct dj_neo4j_relationship* _link,
    unsigned                            _depth
)
{
    d_internal_put_member(_text,
                          "{\"elementId\":",
                          _link->element_id);
    d_internal_put_member(_text,
                          ",\"startNodeElementId\":",
                          _link->start_element_id);
    d_internal_put_member(_text,
                          ",\"endNodeElementId\":",
                          _link->end_element_id);
    d_internal_put_member(_text,
                          ",\"type\":",
                          _link->type);
    d_internal_put_words(_text,
                         ",\"properties\":");
    d_internal_put_value(_text,
                         &_link->properties,
                         _depth);
    d_internal_put_words(_text,
                         "}");

    return;
}

/**
 * @brief Appends a path as an object: its nodes, and its relationships.
 *
 * @param[in,out] _text   the text.
 * @param[in]     _path   the path.
 * @param[in]     _depth  the levels already open, the path among them.
 */
static
void
d_internal_put_path(
    struct dj_internal_text*    _text,
    const struct dj_neo4j_path* _path,
    unsigned                    _depth
)
{
    d_internal_put_words(_text,
                         "{\"nodes\":[");

    for (size_t i = 0u;
         ( (i <= _path->length) &&
           (_text->result == 0) );
         ++i)
    {
        d_internal_put_words(_text,
                             (i == 0u) ? ""
                                       : ",");
        d_internal_put_node(_text,
                            _path->nodes[i],
                            _depth + 1u);
    }

    d_internal_put_words(_text,
                         "],\"relationships\":[");

    for (size_t i = 0u;
         ( (i < _path->length) &&
           (_text->result == 0) );
         ++i)
    {
        d_internal_put_words(_text,
                             (i == 0u) ? ""
                                       : ",");
        d_internal_put_relationship(_text,
                                    _path->relationships[i],
                                    _depth + 1u);
    }

    d_internal_put_words(_text,
                         "]}");

    return;
}

/**
 * @brief Appends a list, or a map as an object.
 *
 * @param[in,out] _text   the text.
 * @param[in]     _value  the list or the map.
 * @param[in]     _depth  the levels already open, this one among them.
 */
static
void
d_internal_put_collection(
    struct dj_internal_text*     _text,
    const struct dj_neo4j_value* _value,
    unsigned                     _depth
)
{
    const bool map = (_value->type == D_NEO4J_TYPE_MAP);

    d_internal_put_words(_text,
                         (map) ? "{"
                               : "[");

    for (size_t i = 0u;
         ( (i < _value->size) &&
           (_text->result == 0) );
         ++i)
    {
        d_internal_put_words(_text,
                             (i == 0u) ? ""
                                       : ",");

        if (map)
        {
            d_internal_put_member(_text,
                                  "",
                                  _value->as.entries[i].key);
            d_internal_put_words(_text,
                                 ":");
        }

        d_internal_put_value(_text,
                             (map) ? &_value->as.entries[i].value
                                   : &_value->as.items[i],
                             _depth);
    }

    d_internal_put_words(_text,
                         (map) ? "}"
                               : "]");

    return;
}

/**
 * @brief Appends a value that has no form of its own in JSON, without the
 *        quotes it takes there.
 *
 * @param[in,out] _text   the text.
 * @param[in]     _value  the value.
 * @return `true`; `false` for a value of any other type, nothing written.
 */
static
bool
d_internal_put_unquoted(
    struct dj_internal_text*     _text,
    const struct dj_neo4j_value* _value
)
{
    int64_t       rest = 0;
    const int64_t clock = d_internal_floor_divide(_value->as.time.nanoseconds,
                                                  NANOSECONDS_A_SECOND,
                                                  &rest);

    switch (_value->type)
    {
        case D_NEO4J_TYPE_DATE:
            d_internal_put_date(_text,
                                _value->as.days);
            break;
        case D_NEO4J_TYPE_TIME:
            d_internal_put_clock(_text,
                                 clock,
                                 rest);
            d_internal_put_offset(_text,
                                  _value->as.time.offset);
            break;
        case D_NEO4J_TYPE_LOCAL_TIME:
            d_internal_put_clock(_text,
                                 clock,
                                 rest);
            break;
        case D_NEO4J_TYPE_DATE_TIME:
        case D_NEO4J_TYPE_LOCAL_DATE_TIME:
            d_internal_put_date_time(_text,
                                     _value);
            break;
        case D_NEO4J_TYPE_DURATION:
            d_internal_put_duration(_text,
                                    &_value->as.duration);
            break;
        case D_NEO4J_TYPE_POINT:
            d_internal_put_point(_text,
                                 &_value->as.point);
            break;
        case D_NEO4J_TYPE_UUID:
            d_internal_put_uuid(_text,
                                _value->as.uuid);
            break;
        case D_NEO4J_TYPE_UNSUPPORTED:
            d_internal_put_words(_text,
                                 _value->as.unsupported->name);
            d_internal_put_words(_text,
                                 ", which needs Bolt ");
            d_internal_put_integer(_text,
                                   _value->as.unsupported->major);
            d_internal_put_words(_text,
                                 ".");
            d_internal_put_integer(_text,
                                   _value->as.unsupported->minor);
            break;
        default:
            return false;
    }

    return true;
}

/**
 * @brief Appends a value JSON has no form of, as text in quotes.
 *
 * @param[in,out] _text   the text.
 * @param[in]     _value  the value.
 *
 * It is written apart first, since a zone's name may be anything and must then
 * be escaped.
 */
static
void
d_internal_put_apart(
    struct dj_internal_text*     _text,
    const struct dj_neo4j_value* _value
)
{
    struct dj_internal_text apart;  // filled before it is read

    memset(&apart,
           0,
           sizeof(apart));

    if (!d_internal_put_unquoted(&apart,
                                 _value))
    {
        _text->result = D_DB_INVALID_ARGUMENT;
    }
    else if (apart.result != 0)
    {
        _text->result = apart.result;
    }
    else
    {
        d_internal_put_quoted(_text,
                              apart.out.data,
                              apart.out.length);
    }

    d_internal_db_buffer_release(&apart.out);

    return;
}

/*
d_internal_put_value
  What has a form in JSON takes it; the rest is text in quotes.
*/
static
void
d_internal_put_value(
    struct dj_internal_text*     _text,
    const struct dj_neo4j_value* _value,
    unsigned                     _depth
)
{
    if ( (_text->result == 0)              &&
         (d_internal_nests(_value->type))  &&
         (_depth >= D_INTERNAL_NEO4J_DEPTH_MAX) )
    {
        _text->result = D_NEO4J_LAYER_TOO_DEEP;
    }

    // the first failure stays
    if (_text->result != 0)
    {
        return;
    }

    switch (_value->type)
    {
        case D_NEO4J_TYPE_NULL:
            d_internal_put_words(_text,
                                 "null");
            break;
        case D_NEO4J_TYPE_BOOLEAN:
            d_internal_put_words(_text,
                                 (_value->as.boolean) ? "true"
                                                      : "false");
            break;
        case D_NEO4J_TYPE_INTEGER:
            d_internal_put_integer(_text,
                                   _value->as.integer);
            break;
        case D_NEO4J_TYPE_FLOAT:
            d_internal_put_real(_text,
                                _value->as.real);
            break;
        case D_NEO4J_TYPE_BYTES:
            d_internal_put_base64(_text,
                                  (const unsigned char*)_value->as.bytes,
                                  _value->size);
            break;
        case D_NEO4J_TYPE_STRING:
            d_internal_put_quoted(_text,
                                  _value->as.text,
                                  _value->size);
            break;
        case D_NEO4J_TYPE_LIST:
        case D_NEO4J_TYPE_MAP:
            d_internal_put_collection(_text,
                                      _value,
                                      _depth + 1u);
            break;
        case D_NEO4J_TYPE_NODE:
            d_internal_put_node(_text,
                                _value->as.node,
                                _depth + 1u);
            break;
        case D_NEO4J_TYPE_RELATIONSHIP:
            d_internal_put_relationship(_text,
                                        _value->as.relationship,
                                        _depth + 1u);
            break;
        case D_NEO4J_TYPE_PATH:
            d_internal_put_path(_text,
                                _value->as.path,
                                _depth + 1u);
            break;
        case D_NEO4J_TYPE_VECTOR:
            d_internal_put_vector(_text,
                                  _value);
            break;
        default:
            d_internal_put_apart(_text,
                                 _value);
            break;
    }

    return;
}

/**
 * @brief Ends a text and hands it over, or lets it go.
 *
 * @param[in,out] _text  the text.
 * @param[out]    _out   receives it, written only on success.
 * @return the text's result.
 */
static
int
d_internal_finish(
    struct dj_internal_text* _text,
    char**                   _out
)
{
    d_internal_put(_text,
                   "",
                   1u);

    if (_text->result != 0)
    {
        d_internal_db_buffer_release(&_text->out);

        return _text->result;
    }

    *_out = _text->out.data;

    return 0;
}

/*
d_neo4j_value_to_json
  The buffer the text grew in is what is handed over.
*/
int
d_neo4j_value_to_json(
    const struct dj_neo4j_value* _value,
    char**                       _json
)
{
    if ( (!_value) ||
         (!_json) )
    {
        return D_DB_INVALID_ARGUMENT;
    }

    struct dj_internal_text text;  // filled before it is read

    memset(&text,
           0,
           sizeof(text));
    d_internal_put_value(&text,
                         _value,
                         0u);

    return d_internal_finish(&text,
                             _json);
}

/*
d_neo4j_value_format
  A text is itself, and what JSON would quote is written without the quotes; NaN
and the infinities, bytes among them, lose theirs after.
*/
int
d_neo4j_value_format(
    const struct dj_neo4j_value* _value,
    char**                       _text
)
{
    if ( (!_value) ||
         (!_text) )
    {
        return D_DB_INVALID_ARGUMENT;
    }

    struct dj_internal_text text;  // filled before it is read

    memset(&text,
           0,
           sizeof(text));

    if (_value->type == D_NEO4J_TYPE_STRING)
    {
        d_internal_put(&text,
                       _value->as.text,
                       _value->size);
    }
    else if (!d_internal_put_unquoted(&text,
                                      _value))
    {
        d_internal_put_value(&text,
                             _value,
                             0u);

        if ( (text.result == 0)       &&
             (text.out.length >= 2u)  &&
             (text.out.data[0] == '"') )
        {
            text.out.length -= 2u;
            memmove(text.out.data,
                    text.out.data + 1,
                    text.out.length);
        }
    }

    return d_internal_finish(&text,
                             _text);
}


#endif  // defined(INT64_MAX)
