/*******************************************************************************
* djinterp [db]                                                    neo4j_value.h
*
* The values Neo4j stores, returns and takes as parameters, every one typed.
*   A value is one struct, its type and a union, whatever it holds: a number, a
* text, a list or a map of values, a node, a relationship, a path, a date, a
* point, a vector. What the layer returns points into memory the layer keeps, as
* the function that returned it says; what a program gives as a parameter, the
* program keeps, for the length of the call.
*   A value nests as Neo4j's do: a list's items are values, a map's entries a
* key and a value, and a node's and a relationship's properties are a map.
*   Times are as Bolt carries them: days and seconds counted from 1970-01-01,
* and nanoseconds apart, so nothing is rounded. The calendar's fields and ISO
* 8601 text are a call away.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/db/c/neo4j/neo4j_value.h"
*     struct dj_neo4j_entry parameters[] =
*     {
*         { "name", d_neo4j_value_string("Ada") },
*         { "born", d_neo4j_value_date(d_neo4j_days_from_date(1815, 12, 10)) }
*     };
*     // neo4j_query.h's functions take parameters and their count
*     if (value->type == D_NEO4J_TYPE_NODE)
*         name = d_neo4j_value_find(value, "name");
*
*   neo4j_query.h and neo4j_cursor.h include it; include it alone to read or
* build values.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. It needs a 64-bit integer type, and
* compiles to nothing without one, as the layer does.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/db/c/neo4j/neo4j_value.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.27
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
    1.  What a value is
         1.  dj_neo4j_type
         2.  dj_neo4j_vector_type
    2.  Times, places and vectors
         1.  dj_neo4j_time
         2.  dj_neo4j_date_time
         3.  dj_neo4j_duration
         4.  dj_neo4j_point
         5.  dj_neo4j_vector
    3.  Values
         1.  dj_neo4j_value
         2.  dj_neo4j_entry
    4.  The graph
         1.  dj_neo4j_node
         2.  dj_neo4j_relationship
         3.  dj_neo4j_path
         4.  dj_neo4j_unsupported
    5.  Coordinate systems
         1.  D_NEO4J_SRID_WGS_84
         2.  D_NEO4J_SRID_WGS_84_3D
         3.  D_NEO4J_SRID_CARTESIAN
         4.  D_NEO4J_SRID_CARTESIAN_3D
2.  MAKING VALUES
    -------------
    1.  Plain values
    2.  Collections
    3.  Times and places
    4.  Vectors and UUIDs
3.  READING VALUES
    --------------
    1.  Names
    2.  Finding
    3.  Conversions
    4.  Equality
4.  THE CALENDAR
    ------------
    1.  Dates
5.  KEEPING AND WRITING
    -------------------
    1.  Copies
    2.  Text
*/

#ifndef DJINTERP_C_DB_NEO4J_VALUE_H
#define DJINTERP_C_DB_NEO4J_VALUE_H 1

// std
#include <stddef.h>  // size_t, NULL
#include <string.h>  // memcpy, memset, strlen
// djinterp
#include "../../../../c/djinterp.h"  // framework root
#include "../db_common.h"            // D_DB_*
// re_std
#include "../../../../../re_std/c/cstdint/dstdint.h"  // INT64_MAX: the floor;
                                                      // int32_t, int64_t


// 64-bit floor: this header needs a 64-bit integer type, which dstdint.h
// declares only where the build can spell one. Below it - ISO strict C++98
// wherever int64_t is `long long`: a 32-bit target, 64-bit Windows or macOS -
// the header compiles to nothing.
#if defined(INT64_MAX)

D_EXTERN_C_BEGIN

// forward declarations
// each holds values, and a value points at one
struct dj_neo4j_value;
struct dj_neo4j_entry;
struct dj_neo4j_node;
struct dj_neo4j_relationship;
struct dj_neo4j_path;
struct dj_neo4j_unsupported;


//==============================================================================
// 1.  TYPES
//==============================================================================

// 1.1    What a value is
//------------------------------------------------------------------------------
// 1.1.1
// dj_neo4j_type
//   enum: what a value is. Each is one of Neo4j's own types, or, last, one the
// server says the connection's version of Bolt cannot carry.
enum dj_neo4j_type
{
    D_NEO4J_TYPE_NULL = 0,         // null
    D_NEO4J_TYPE_BOOLEAN,          // true or false
    D_NEO4J_TYPE_INTEGER,          // a 64-bit signed integer
    D_NEO4J_TYPE_FLOAT,            // a double
    D_NEO4J_TYPE_BYTES,            // bytes
    D_NEO4J_TYPE_STRING,           // text, in UTF-8
    D_NEO4J_TYPE_LIST,             // values in order, of any types
    D_NEO4J_TYPE_MAP,              // values by name
    D_NEO4J_TYPE_NODE,             // a node: labels and properties
    D_NEO4J_TYPE_RELATIONSHIP,     // a relationship: a type, two ends and
                                   // properties
    D_NEO4J_TYPE_PATH,             // nodes, and the relationships between them
    D_NEO4J_TYPE_DATE,             // a calendar date
    D_NEO4J_TYPE_TIME,             // a time of day, with its offset from UTC
    D_NEO4J_TYPE_LOCAL_TIME,       // a time of day
    D_NEO4J_TYPE_DATE_TIME,        // a point in time, with an offset or a zone
    D_NEO4J_TYPE_LOCAL_DATE_TIME,  // a date and a time of day
    D_NEO4J_TYPE_DURATION,         // months, days, seconds and nanoseconds
    D_NEO4J_TYPE_POINT,            // a point of two or three dimensions
    D_NEO4J_TYPE_VECTOR,           // numbers of one type (Bolt 6.0)
    D_NEO4J_TYPE_UUID,             // a UUID (Bolt 6.1)
    D_NEO4J_TYPE_UNSUPPORTED       // of a type newer than the connection
};

// 1.1.2
// dj_neo4j_vector_type
//   enum: what a vector's numbers are.
enum dj_neo4j_vector_type
{
    D_NEO4J_VECTOR_INT8 = 0,  // int8_t
    D_NEO4J_VECTOR_INT16,     // int16_t
    D_NEO4J_VECTOR_INT32,     // int32_t
    D_NEO4J_VECTOR_INT64,     // int64_t
    D_NEO4J_VECTOR_FLOAT32,   // float
    D_NEO4J_VECTOR_FLOAT64    // double
};

// 1.2    Times, places and vectors
//------------------------------------------------------------------------------
// 1.2.1
// dj_neo4j_time
//   struct: a time of day: the nanoseconds since midnight, and, for a TIME,
// the seconds its clock is ahead of UTC; a LOCAL_TIME has none, and the field
// is 0.
struct dj_neo4j_time
{
    int64_t nanoseconds;  // 0 to 86399999999999
    int32_t offset;       // seconds east of UTC
};

// 1.2.2
// dj_neo4j_date_time
//   struct: a date and a time. For a DATE_TIME the seconds are UTC's since
// 1970-01-01, whatever its offset, and `zone` is the name of the zone it was
// given in, or NULL where it was given an offset; the server alone knows a
// zone's offset. For a LOCAL_DATE_TIME they count from 1970-01-01T00:00:00 on
// the same clock, and offset and zone are 0 and NULL.
struct dj_neo4j_date_time
{
    int64_t     seconds;      // since 1970-01-01
    int32_t     nanoseconds;  // 0 to 999999999, always forward
    int32_t     offset;       // seconds east of UTC; 0 beside a zone
    const char* zone;         // "Europe/Stockholm"; NULL: the offset
};

// 1.2.3
// dj_neo4j_duration
//   struct: a length of time, in the four parts Neo4j keeps apart, since a
// month has no fixed number of days nor a day of seconds. Any may be negative
// but the nanoseconds.
struct dj_neo4j_duration
{
    int64_t months;       // twelve a year
    int64_t days;         // seven a week
    int64_t seconds;      // the hours and the minutes too
    int32_t nanoseconds;  // 0 to 999999999
};

// 1.2.4
// dj_neo4j_point
//   struct: a point, in the coordinate system its SRID names (1.5): x and y
// are a longitude and a latitude in degrees, or lengths; z, a height, where
// there are three dimensions, and 0 where there are two.
struct dj_neo4j_point
{
    int32_t  srid;        // D_NEO4J_SRID_*, or another
    unsigned dimensions;  // 2 or 3
    double   x;           // the longitude, or the first coordinate
    double   y;           // the latitude, or the second
    double   z;           // the height, or the third
};

// 1.2.5
// dj_neo4j_vector
//   struct: numbers of one type, in this machine's own byte order; the
// value's size counts them.
struct dj_neo4j_vector
{
    enum dj_neo4j_vector_type type;  // what `data` points at
    const void*               data;  // the numbers, aligned for their type
};

// 1.3    Values
//------------------------------------------------------------------------------
// 1.3.1
// dj_neo4j_value
//   struct: one value. `type` says which member of `as` holds it, and `size`
// how much: a text's or a run of bytes' length in bytes, a list's items, a
// map's entries, a vector's numbers; 0 for every other type. A text the layer
// returns is followed by a NUL the size does not count, so it reads as a C
// string. All zero is null.
struct dj_neo4j_value
{
    enum dj_neo4j_type type;  // which member of `as`
    size_t             size;  // see above
    union
    {
        bool                                boolean;       // BOOLEAN
        int64_t                             integer;       // INTEGER
        double                              real;          // FLOAT
        const void*                         bytes;         // BYTES
        const char*                         text;          // STRING
        const struct dj_neo4j_value*        items;         // LIST
        const struct dj_neo4j_entry*        entries;       // MAP
        const struct dj_neo4j_node*         node;          // NODE
        const struct dj_neo4j_relationship* relationship;  // RELATIONSHIP
        const struct dj_neo4j_path*         path;          // PATH
        int64_t                             days;          // DATE: days since
                                                           // 1970-01-01
        struct dj_neo4j_time                time;          // TIME, LOCAL_TIME
        struct dj_neo4j_date_time           date_time;     // DATE_TIME,
                                                           // LOCAL_DATE_TIME
        struct dj_neo4j_duration            duration;      // DURATION
        struct dj_neo4j_point               point;         // POINT
        struct dj_neo4j_vector              vector;        // VECTOR
        unsigned char                       uuid[16];      // UUID
        const struct dj_neo4j_unsupported*  unsupported;   // UNSUPPORTED
    } as;
};

// 1.3.2
// dj_neo4j_entry
//   struct: one of a map's entries, and one parameter of a query: a name and
// its value. Positional initializers fill it in order, { "name", value }.
//   No name in the graph holds a NUL. One that a statement makes up may, as in
// {`a\u0000b`: 1}, and ends here at the NUL; so does a column's.
struct dj_neo4j_entry
{
    const char*           key;    // the name, NUL-terminated
    struct dj_neo4j_value value;  // its value
};

// 1.4    The graph
//------------------------------------------------------------------------------
// 1.4.1
// dj_neo4j_node
//   struct: a node as the server had it when it sent it. The element id names
// it for as long as the transaction that read it, and is what Cypher's
// elementId() gives; `id` is the number id() gives, which Neo4j has deprecated.
struct dj_neo4j_node
{
    int64_t               id;           // the deprecated number
    const char*           element_id;   // its identity
    size_t                label_count;  // its labels
    const char* const*    labels;       // label_count names; NULL for none
    struct dj_neo4j_value properties;   // a MAP
};

// 1.4.2
// dj_neo4j_relationship
//   struct: a relationship as the server had it when it sent it, and the nodes
// it goes from and to.
struct dj_neo4j_relationship
{
    int64_t               id;                // the deprecated numbers: its own,
    int64_t               start_id;          // and its two nodes'
    int64_t               end_id;
    const char*           element_id;        // its identity
    const char*           start_element_id;  // the node it goes from
    const char*           end_element_id;    // the node it goes to
    const char*           type;              // its type's name
    struct dj_neo4j_value properties;        // a MAP
};

// 1.4.3
// dj_neo4j_path
//   struct: a walk through the graph: `length` relationships, and the nodes
// between them, one more. relationships[i] joins nodes[i] and nodes[i + 1],
// walked either way: its start_element_id says which it goes from.
struct dj_neo4j_path
{
    size_t                                     length;
    const struct dj_neo4j_node* const*         nodes;          // length + 1
    const struct dj_neo4j_relationship* const* relationships;  // length; NULL
                                                               // for none
};

// 1.4.4
// dj_neo4j_unsupported
//   struct: what the server says of a value it could not send, its type being
// newer than the version of Bolt the connection speaks.
struct dj_neo4j_unsupported
{
    const char* name;     // the type's name
    int64_t     major;    // the version of Bolt that first carries it
    int64_t     minor;
    const char* message;  // more, in the server's words; "" for none
};

// 1.5    Coordinate systems
//------------------------------------------------------------------------------
// 1.5.1
// D_NEO4J_SRID_WGS_84
//   constant: a longitude and a latitude in degrees, WGS 84 (EPSG 4326).
#define D_NEO4J_SRID_WGS_84        4326

// 1.5.2
// D_NEO4J_SRID_WGS_84_3D
//   constant: the same with a height in meters (EPSG 4979).
#define D_NEO4J_SRID_WGS_84_3D     4979

// 1.5.3
// D_NEO4J_SRID_CARTESIAN
//   constant: plain x and y (SR-ORG 7203).
#define D_NEO4J_SRID_CARTESIAN     7203

// 1.5.4
// D_NEO4J_SRID_CARTESIAN_3D
//   constant: plain x, y and z (SR-ORG 9157).
#define D_NEO4J_SRID_CARTESIAN_3D  9157


//==============================================================================
// 2.  MAKING VALUES
//==============================================================================
// Each returns a value by value, for an array of parameters above all. None
// allocates or fails, and none copies what a pointer points at: that stays the
// caller's, and is read when the value is sent.

// 2.1    Plain values
//------------------------------------------------------------------------------
// plain values - null; a boolean; an integer; a double; a text up to its NUL,
// or null for a NULL pointer; a text or bytes of a length of their own, a NULL
// pointer allowed where that is 0
D_INLINE
struct dj_neo4j_value
d_neo4j_value_null(void)
{
    struct dj_neo4j_value value;  // filled before it is read

    memset(&value,
           0,
           sizeof(value));

    return value;
}

D_INLINE
struct dj_neo4j_value
d_neo4j_value_boolean(
    bool _boolean
)
{
    struct dj_neo4j_value value = d_neo4j_value_null();

    value.type       = D_NEO4J_TYPE_BOOLEAN;
    value.as.boolean = _boolean;

    return value;
}

D_INLINE
struct dj_neo4j_value
d_neo4j_value_integer(
    int64_t _integer
)
{
    struct dj_neo4j_value value = d_neo4j_value_null();

    value.type       = D_NEO4J_TYPE_INTEGER;
    value.as.integer = _integer;

    return value;
}

D_INLINE
struct dj_neo4j_value
d_neo4j_value_float(
    double _real
)
{
    struct dj_neo4j_value value = d_neo4j_value_null();

    value.type    = D_NEO4J_TYPE_FLOAT;
    value.as.real = _real;

    return value;
}

D_INLINE
struct dj_neo4j_value
d_neo4j_value_string_of(
    const char* _text,
    size_t      _size
)
{
    struct dj_neo4j_value value = d_neo4j_value_null();

    value.type    = D_NEO4J_TYPE_STRING;
    value.size    = _size;
    value.as.text = _text;

    return value;
}

D_INLINE
struct dj_neo4j_value
d_neo4j_value_string(
    const char* _text
)
{
    return (_text) ? d_neo4j_value_string_of(_text,
                                             strlen(_text))
                   : d_neo4j_value_null();
}

D_INLINE
struct dj_neo4j_value
d_neo4j_value_bytes(
    const void* _bytes,
    size_t      _size
)
{
    struct dj_neo4j_value value = d_neo4j_value_null();

    value.type     = D_NEO4J_TYPE_BYTES;
    value.size     = _size;
    value.as.bytes = _bytes;

    return value;
}

// 2.2    Collections
//------------------------------------------------------------------------------
// collections - a list of `_count` items, and a map of `_count` entries, both
// the caller's arrays; NULL allowed where the count is 0
D_INLINE
struct dj_neo4j_value
d_neo4j_value_list(
    const struct dj_neo4j_value* _items,
    size_t                       _count
)
{
    struct dj_neo4j_value value = d_neo4j_value_null();

    value.type     = D_NEO4J_TYPE_LIST;
    value.size     = _count;
    value.as.items = _items;

    return value;
}

D_INLINE
struct dj_neo4j_value
d_neo4j_value_map(
    const struct dj_neo4j_entry* _entries,
    size_t                       _count
)
{
    struct dj_neo4j_value value = d_neo4j_value_null();

    value.type       = D_NEO4J_TYPE_MAP;
    value.size       = _count;
    value.as.entries = _entries;

    return value;
}

// 2.3    Times and places
//------------------------------------------------------------------------------
// times - a date, as days since 1970-01-01 (d_neo4j_days_from_date counts
// them); a time of day, with its offset or without one; a point in time, as
// UTC's seconds since 1970-01-01, in a zone, or, for a NULL zone, at an
// offset; a date and time without either; and a duration
D_INLINE
struct dj_neo4j_value
d_neo4j_value_date(
    int64_t _days
)
{
    struct dj_neo4j_value value = d_neo4j_value_null();

    value.type    = D_NEO4J_TYPE_DATE;
    value.as.days = _days;

    return value;
}

D_INLINE
struct dj_neo4j_value
d_neo4j_value_time(
    int64_t _nanoseconds,
    int32_t _offset
)
{
    struct dj_neo4j_value value = d_neo4j_value_null();

    value.type                = D_NEO4J_TYPE_TIME;
    value.as.time.nanoseconds = _nanoseconds;
    value.as.time.offset      = _offset;

    return value;
}

D_INLINE
struct dj_neo4j_value
d_neo4j_value_local_time(
    int64_t _nanoseconds
)
{
    struct dj_neo4j_value value = d_neo4j_value_time(_nanoseconds,
                                                     0);

    value.type = D_NEO4J_TYPE_LOCAL_TIME;

    return value;
}

D_INLINE
struct dj_neo4j_value
d_neo4j_value_date_time(
    int64_t     _seconds,
    int32_t     _nanoseconds,
    int32_t     _offset,
    const char* _zone
)
{
    struct dj_neo4j_value value = d_neo4j_value_null();

    value.type                     = D_NEO4J_TYPE_DATE_TIME;
    value.as.date_time.seconds     = _seconds;
    value.as.date_time.nanoseconds = _nanoseconds;
    value.as.date_time.offset      = (_zone) ? 0
                                             : _offset;
    value.as.date_time.zone        = _zone;

    return value;
}

D_INLINE
struct dj_neo4j_value
d_neo4j_value_local_date_time(
    int64_t _seconds,
    int32_t _nanoseconds
)
{
    struct dj_neo4j_value value = d_neo4j_value_date_time(_seconds,
                                                          _nanoseconds,
                                                          0,
                                                          NULL);

    value.type = D_NEO4J_TYPE_LOCAL_DATE_TIME;

    return value;
}

D_INLINE
struct dj_neo4j_value
d_neo4j_value_duration(
    int64_t _months,
    int64_t _days,
    int64_t _seconds,
    int32_t _nanoseconds
)
{
    struct dj_neo4j_value value = d_neo4j_value_null();

    value.type                    = D_NEO4J_TYPE_DURATION;
    value.as.duration.months      = _months;
    value.as.duration.days        = _days;
    value.as.duration.seconds     = _seconds;
    value.as.duration.nanoseconds = _nanoseconds;

    return value;
}

// places - a point of two dimensions or of three, in the coordinate system
// `_srid` names (1.5)
D_INLINE
struct dj_neo4j_value
d_neo4j_value_point(
    int32_t _srid,
    double  _x,
    double  _y
)
{
    struct dj_neo4j_value value = d_neo4j_value_null();

    value.type                = D_NEO4J_TYPE_POINT;
    value.as.point.srid       = _srid;
    value.as.point.dimensions = 2u;
    value.as.point.x          = _x;
    value.as.point.y          = _y;

    return value;
}

D_INLINE
struct dj_neo4j_value
d_neo4j_value_point_3d(
    int32_t _srid,
    double  _x,
    double  _y,
    double  _z
)
{
    struct dj_neo4j_value value = d_neo4j_value_point(_srid,
                                                      _x,
                                                      _y);

    value.as.point.dimensions = 3u;
    value.as.point.z          = _z;

    return value;
}

// 2.4    Vectors and UUIDs
//------------------------------------------------------------------------------
// vectors and UUIDs - `_count` numbers of one type, the caller's array, in
// this machine's byte order (a connection of Bolt 6.0 or later sends one); and
// the 16 bytes of a UUID, copied, in the order they are written (6.1)
D_INLINE
struct dj_neo4j_value
d_neo4j_value_vector(
    enum dj_neo4j_vector_type _type,
    const void*               _data,
    size_t                    _count
)
{
    struct dj_neo4j_value value = d_neo4j_value_null();

    value.type           = D_NEO4J_TYPE_VECTOR;
    value.size           = _count;
    value.as.vector.type = _type;
    value.as.vector.data = _data;

    return value;
}

D_INLINE
struct dj_neo4j_value
d_neo4j_value_uuid(
    const unsigned char _uuid[16]
)
{
    struct dj_neo4j_value value = d_neo4j_value_null();

    value.type = D_NEO4J_TYPE_UUID;
    memcpy(value.as.uuid,
           _uuid,
           sizeof(value.as.uuid));

    return value;
}


//==============================================================================
// 3.  READING VALUES
//==============================================================================

// 3.1    Names
//------------------------------------------------------------------------------
// names - a type's name as Neo4j writes it ("Integer", "ZonedDateTime"), and
// the size in bytes of one of a vector's numbers; "" and 0 for a value outside
// the enum. Neither can fail
const char*
d_neo4j_type_name(
    enum dj_neo4j_type _type
) D_NOTHROW;

size_t
d_neo4j_vector_type_size(
    enum dj_neo4j_vector_type _type
) D_NOTHROW;

// 3.2    Finding
//------------------------------------------------------------------------------
/**
 * @brief Finds a value by its name in a map, or among the properties of a node
 *        or a relationship.
 *
 * @param[in] _value  the map, the node or the relationship; may be `NULL`.
 * @param[in] _key    the name, compared exactly.
 * @return the value, which lives as long as the one it is in; `NULL` where
 *         there is none of that name, and for a value of any other type. A
 *         name given twice finds the last, as the server reads one.
 */
const struct dj_neo4j_value*
d_neo4j_value_find(
    const struct dj_neo4j_value* _value,
    const char*                  _key
) D_NOTHROW;

// 3.3    Conversions
//------------------------------------------------------------------------------
// conversions - each writes a value as one type, and returns 0, where the
// value is of that type or converts to it exactly: an integer from a float
// without a fraction, a float from an integer a double holds. Anything else,
// null among it, is D_DB_MISMATCH, and a NULL argument D_DB_INVALID_ARGUMENT;
// nothing is written then. The text of a STRING points into the value.
int
d_neo4j_value_to_bool(
    const struct dj_neo4j_value* _value,
    bool*                        _out
) D_NOTHROW;

int
d_neo4j_value_to_int64(
    const struct dj_neo4j_value* _value,
    int64_t*                     _out
) D_NOTHROW;

int
d_neo4j_value_to_double(
    const struct dj_neo4j_value* _value,
    double*                      _out
) D_NOTHROW;

int
d_neo4j_value_to_text(
    const struct dj_neo4j_value* _value,
    const char**                 _out
) D_NOTHROW;

// 3.4    Equality
//------------------------------------------------------------------------------
/**
 * @brief Whether two values are the same: of one type, and equal in it.
 *
 * @note Stricter than Cypher's `=`: 1 and 1.0 differ, null equals null, and a
 *       NaN equals a NaN. Maps compare whatever their order; nodes and
 *       relationships by their element ids, as Cypher does. What a server could
 *       not send (UNSUPPORTED) is not known, and equals itself alone.
 *
 * @param[in] _a  one value.
 * @param[in] _b  the other.
 * @return true if they are; false otherwise, and where only one is `NULL`.
 */
bool
d_neo4j_value_equal(
    const struct dj_neo4j_value* _a,
    const struct dj_neo4j_value* _b
) D_NOTHROW;


//==============================================================================
// 4.  THE CALENDAR
//==============================================================================

// 4.1    Dates
//------------------------------------------------------------------------------
// dates - days since 1970-01-01 from a date of the Gregorian calendar, carried
// back before it began as Neo4j does, year 0 being 1 BC; a month outside 1 to
// 12 or a day outside 1 to 31 is taken as it counts, the 32nd of January the
// 1st of February. And back: each out-parameter may be NULL. Neither can fail
int64_t
d_neo4j_days_from_date(
    int64_t _year,
    int     _month,
    int     _day
) D_NOTHROW;

void
d_neo4j_date_from_days(
    int64_t  _days,
    int64_t* _year,
    int*     _month,
    int*     _day
) D_NOTHROW;


//==============================================================================
// 5.  KEEPING AND WRITING
//==============================================================================

// 5.1    Copies
//------------------------------------------------------------------------------
/**
 * @brief Copies a value and everything it points at into one allocation, to
 *        keep it past what it was read from.
 *
 * @note A path's copy holds a node or a relationship once, however often the
 *       path passes it, as what a server sent does.
 *
 * @param[in]  _value  the value.
 * @param[out] _copy   receives the copy; written only on success.
 * @return 0; D_NEO4J_LAYER_NO_MEMORY; D_NEO4J_LAYER_TOO_DEEP for one nested
 *         deeper than D_CFG_NEO4J_DEPTH_MAX; D_DB_INVALID_ARGUMENT for a `NULL`
 *         argument or a value of no known type.
 * @post On success the caller releases `*_copy` with d_db_free.
 */
int
d_neo4j_value_copy(
    const struct dj_neo4j_value* _value,
    struct dj_neo4j_value**      _copy
) D_NOTHROW;

// 5.2    Text
//------------------------------------------------------------------------------
/**
 * @brief Writes a value as JSON, or, for one of the types JSON has no form of,
 *        as text in JSON's quotes.
 *
 * @note A date, a time and a duration are ISO 8601's text; a point is WKT with
 *       its SRID before it, "SRID=4326;POINT (12.99 55.61)"; bytes are base64;
 *       a NaN and the infinities are the text Neo4j writes, "NaN", "Infinity"
 *       and "-Infinity". A node is an object with elementId, labels and
 *       properties; a relationship one with elementId, startNodeElementId,
 *       endNodeElementId, type and properties; a path one with nodes and
 *       relationships.
 *
 * @param[in]  _value  the value.
 * @param[out] _json   receives the text, NUL-terminated; written only on
 *                     success.
 * @return as d_neo4j_value_copy, and D_NEO4J_LAYER_TOO_LARGE for a text of more
 *         than D_CFG_NEO4J_MESSAGE_MAX bytes with its NUL: a path's has a node
 *         each time the path passes it.
 * @post On success the caller releases `*_json` with d_db_free.
 */
int
d_neo4j_value_to_json(
    const struct dj_neo4j_value* _value,
    char**                       _json
) D_NOTHROW;

/**
 * @brief Writes a value as d_neo4j_value_to_json does, but a text, a date and
 *        whatever else JSON quotes without the quotes: as a column of rows
 *        shows it.
 *
 * @param[in]  _value  the value.
 * @param[out] _text   receives the text, NUL-terminated; written only on
 *                     success.
 * @return as d_neo4j_value_to_json.
 * @post On success the caller releases `*_text` with d_db_free.
 */
int
d_neo4j_value_format(
    const struct dj_neo4j_value* _value,
    char**                       _text
) D_NOTHROW;

D_EXTERN_C_END

#endif  // defined(INT64_MAX)


#endif  // DJINTERP_C_DB_NEO4J_VALUE_H
