/*******************************************************************************
* djinterp [utility]                                                    dvalue.h
*
* A tagged value: nothing, a truth value, an integer, a real, text, bytes, a
* list, a table, or a host's object.
*   It is the value djinterp's interpreter passes between djins, and the one
* dawk's awk values are built on. awk's own rules - the numeric string, the
* value that is "" and 0 at once, comparison and conversion - are not here: dawk
* keeps them in its own value, which embeds this one.
*
*   A value owns what it holds. Text, bytes, a list and a table are copied in
* and freed by d_value_clear, and d_value_copy copies them deep. A host's object
* is the exception: the value holds it, and never frees or copies it, so the
* host keeps the object alive for as long as any value holds it.
*
*   A table's keys are text, and it is iterated in the order its keys were first
* inserted: a record prints and compares in the order it was written. awk's
* associative arrays are tables, and awk leaves their order unspecified, so
* insertion order is one awk may keep.
*
* HOW TO USE
* ----------
*     struct dj_value  record;
*     struct dj_value* name;
*
*     d_value_init(&record);
*
*     if ( (d_value_set_table(&record)) &&
*          ((name = d_value_table_insert(&record, "name", 4)) != NULL) &&
*          (d_value_set_text(name, "ada", 3)) )
*     {
*         ... d_value_table_get(&record, "name", 4) reads it back ...
*     }
*
*     d_value_clear(&record);
* and, to compare two values by a language's own rule for the pairs inside:
*     int same = d_value_equal_with(&a, &b, rule, context, 0);  // 1, 0, -1
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. The header needs a 64-bit integer:
* where re_std has none (RE_STD_HAS_INT64 is 0), it declares nothing.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/util/dvalue.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
    1.  Tags
         1.  dj_value_tag
    2.  Hooks
         1.  dj_value_fn_extern_text
         2.  dj_value_fn_equal
    3.  Values
         1.  dj_value_list
         2.  dj_value_table
         3.  dj_value_extern
         4.  dj_value
2.  OPERATIONS
    ----------
    1.  Lifecycle
    2.  Setting
    3.  Reading
    4.  Lists
    5.  Tables
    6.  Comparison
*/

#ifndef DJINTERP_C_UTIL_DVALUE_H
#define DJINTERP_C_UTIL_DVALUE_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "../djinterp.h"  // framework root
// re_std
#include "../../../re_std/c/cstdint/dstdint.h"  // int64_t, uint8_t

#if !defined(D_EXTERN_C_BEGIN)
    #error "dvalue.h needs D_EXTERN_C_BEGIN; \
define it or set D_CFG_DEFINE_EXTERN_C to 1"
#endif

#if RE_STD_HAS_INT64

D_EXTERN_C_BEGIN

// forward declarations
struct dj_value;  // defined in 1.3.4; the hooks in 1.2 name it


//==============================================================================
// 1.  TYPES
//==============================================================================
// What a value may be, the one hook a host's object supplies, and the value.

// 1.1    Tags
//------------------------------------------------------------------------------
// 1.1.1
// dj_value_tag
//   enum: what a value is.  D_VALUE_NONE is nothing, the value every value
// starts as and returns to when cleared.  D_VALUE_TEXT holds UTF-8, and
// D_VALUE_BYTES holds any bytes; d_value_set_text refuses what is not UTF-8,
// so a file's content that is not text goes in as bytes.  An integer and a
// real are apart, so `7 / 2` and an index never pass through a double.
enum dj_value_tag
{
    D_VALUE_NONE = 0,
    D_VALUE_BOOLEAN,
    D_VALUE_INTEGER,
    D_VALUE_REAL,
    D_VALUE_TEXT,
    D_VALUE_BYTES,
    D_VALUE_LIST,
    D_VALUE_TABLE,
    D_VALUE_EXTERN
};

// 1.2    Hooks
//------------------------------------------------------------------------------
// What a host or a language supplies: an object's text, and the rule that
// says when two values are equal.

// 1.2.1
// dj_value_fn_extern_text
//   type: yields the text of a host's object.  The buffer must stay valid
// until the object changes or no value holds it.  Returns NULL when the object
// has no text, which a reader then treats as empty.
typedef const char*
(*dj_value_fn_extern_text)(void*   _object,
                           void*   _user,
                           size_t* _out_length);

// 1.2.2
// dj_value_fn_equal
//   type: a language's rule for whether two values are equal, for every pair
// d_value_equal_with does not walk itself: two values that are not both
// lists, nor both tables.  Returns 1 when they are equal, 0 when they are not,
// and -1 when they cannot be compared, which ends the comparison; any other
// result is taken as -1.
typedef int
(*dj_value_fn_equal)(const struct dj_value* _a,
                     const struct dj_value* _b,
                     void*                  _context);

// 1.3    Values
//------------------------------------------------------------------------------
// 1.3.1
// dj_value_list
//   struct: an ordered sequence of values; opaque.
struct dj_value_list;

// 1.3.2
// dj_value_table
//   struct: text keys to values, in the order the keys were first inserted;
// opaque.
struct dj_value_table;

// 1.3.3
// dj_value_extern
//   struct: a host's object, which the value holds without owning.
struct dj_value_extern
{
    void*                   object;  // the host's object
    void*                   user;    // handed to `text`
    dj_value_fn_extern_text text;    // its text; NULL when it has none
};

// 1.3.4
// dj_value
//   struct: a tagged value, complete so that another value can embed it, as
// dawk's awk value does.  Read it through sections 2.3 to 2.5; its members
// are set only by section 2.
struct dj_value
{
    enum dj_value_tag tag;

    union
    {
        bool                   boolean;
        int64_t                integer;
        double                 real;

        struct
        {
            char*  data;    // NUL-terminated, for C's sake
            size_t length;  // the bytes before the NUL
        }                      text;

        struct
        {
            uint8_t* data;
            size_t   length;
        }                      bytes;

        struct dj_value_list*  list;
        struct dj_value_table* table;
        struct dj_value_extern host;
    } as;
};


//==============================================================================
// 2.  OPERATIONS
//==============================================================================
// Every operation that allocates reports a failure by returning false or
// NULL, and leaves the value as it was. None is safe across threads on one
// value.

// 2.1    Lifecycle
//------------------------------------------------------------------------------
/**
 * @brief Makes a value nothing, without reading what it held.
 *
 * @param[out] _value  the value; one not yet initialised, or one moved from.
 */
void
d_value_init(
    struct dj_value* _value
);

/**
 * @brief Frees what a value holds, and makes it nothing.
 *
 * @param[in,out] _value  the value. A host's object is left to the host.
 */
void
d_value_clear(
    struct dj_value* _value
);

/**
 * @brief Makes one value a deep copy of another.
 *
 * @param[out] _out    the copy, cleared first.
 * @param[in]  _value  the value copied; a host's object is shared, not copied.
 * @return true, or false if memory ran out, `_out` then nothing.
 */
bool
d_value_copy(
    struct dj_value*       _out,
    const struct dj_value* _value
);

/**
 * @brief Moves what one value holds into another, leaving the first nothing.
 *
 * @param[out]    _out    the destination, cleared first.
 * @param[in,out] _value  the source, nothing afterwards.
 */
void
d_value_move(
    struct dj_value* _out,
    struct dj_value* _value
);

// 2.2    Setting
//------------------------------------------------------------------------------
// Each clears the value before it sets it, so what the value held is freed.
/**
 * @brief Makes a value a truth value.
 *
 * @param[in,out] _value    the value.
 * @param[in]     _boolean  the truth value.
 */
void
d_value_set_boolean(
    struct dj_value* _value,
    bool             _boolean
);

/**
 * @brief Makes a value an integer.
 *
 * @param[in,out] _value    the value.
 * @param[in]     _integer  the integer.
 */
void
d_value_set_integer(
    struct dj_value* _value,
    int64_t          _integer
);

/**
 * @brief Makes a value a real.
 *
 * @param[in,out] _value  the value.
 * @param[in]     _real   the real.
 */
void
d_value_set_real(
    struct dj_value* _value,
    double           _real
);

/**
 * @brief Makes a value text, copying it in.
 *
 * @param[in,out] _value   the value.
 * @param[in]     _text    the text; it may hold NUL bytes.
 * @param[in]     _length  how many bytes it has.
 * @return true; or false, the value unchanged, if the bytes are not UTF-8 or
 *         memory ran out.
 */
bool
d_value_set_text(
    struct dj_value* _value,
    const char*      _text,
    size_t           _length
);

/**
 * @brief Makes a value bytes, copying them in.
 *
 * @param[in,out] _value   the value.
 * @param[in]     _bytes   the bytes; may be NULL when _length is 0.
 * @param[in]     _length  how many bytes it has.
 * @return true; or false, the value unchanged, if memory ran out.
 */
bool
d_value_set_bytes(
    struct dj_value* _value,
    const uint8_t*   _bytes,
    size_t           _length
);

/**
 * @brief Makes a value an empty list.
 *
 * @param[in,out] _value  the value.
 * @return true, or false if memory ran out, the value unchanged.
 */
bool
d_value_set_list(
    struct dj_value* _value
);

/**
 * @brief Makes a value an empty table.
 *
 * @param[in,out] _value  the value.
 * @return true, or false if memory ran out, the value unchanged.
 */
bool
d_value_set_table(
    struct dj_value* _value
);

/**
 * @brief Makes a value a host's object, held and not owned.
 *
 * @param[in,out] _value  the value.
 * @param[in]     _host   the object, its user data and its text function; NULL
 *                        makes the value nothing.
 */
void
d_value_set_extern(
    struct dj_value*              _value,
    const struct dj_value_extern* _host
);

// 2.3    Reading
//------------------------------------------------------------------------------
/**
 * @brief What a value is.
 *
 * @param[in] _value  the value; NULL is nothing.
 * @return its tag.
 */
enum dj_value_tag
d_value_tag(
    const struct dj_value* _value
);

/**
 * @brief Reads a truth value.
 *
 * @param[in]  _value  the value.
 * @param[out] _out    receives it; unchanged when the tag is another.
 * @return true when the value is a truth value, else false. No conversion is
 *         made, here or by d_value_get_integer and d_value_get_real.
 */
bool
d_value_get_boolean(
    const struct dj_value* _value,
    bool*                  _out
);

/**
 * @brief Reads an integer.
 *
 * @param[in]  _value  the value.
 * @param[out] _out    receives it; unchanged when the tag is another.
 * @return true when the value is an integer, else false; a real is not read as
 *         one.
 */
bool
d_value_get_integer(
    const struct dj_value* _value,
    int64_t*               _out
);

/**
 * @brief Reads a real.
 *
 * @param[in]  _value  the value.
 * @param[out] _out    receives it; unchanged when the tag is another.
 * @return true when the value is a real, else false; an integer is not read as
 *         one.
 */
bool
d_value_get_real(
    const struct dj_value* _value,
    double*                _out
);

/**
 * @brief Gives a text value's text, or a host's object's.
 *
 * @param[in]  _value       the value.
 * @param[out] _out_length  the text's length; may be NULL.
 * @return the text, NUL-terminated for text; NULL for any other tag, and for
 *         an object with no text.
 */
const char*
d_value_text(
    const struct dj_value* _value,
    size_t*                _out_length
);

/**
 * @brief Gives a bytes value's bytes.
 *
 * @param[in]  _value       the value.
 * @param[out] _out_length  how many there are; may be NULL.
 * @return the bytes, never NULL for a bytes value, even an empty one; NULL for
 *         any other tag.
 */
const uint8_t*
d_value_bytes(
    const struct dj_value* _value,
    size_t*                _out_length
);

// 2.4    Lists
//------------------------------------------------------------------------------
// A list's values are its own; a pointer one of these returns stays valid
// until the list changes length.
/**
 * @brief How many values a list holds.
 *
 * @param[in] _list  a list value.
 * @return the count; 0 for anything but a list.
 */
size_t
d_value_list_count(
    const struct dj_value* _list
);

/**
 * @brief A list's value at an index, to change.
 *
 * @param[in,out] _list   a list value.
 * @param[in]     _index  the index, from 0.
 * @return the value; NULL past the end, or for anything but a list.
 */
struct dj_value*
d_value_list_at(
    struct dj_value* _list,
    size_t           _index
);

// as d_value_list_at, for reading a list that is const
/**
 * @brief A list's value at an index, as d_value_list_at, for reading a list
 *        that is const.
 *
 * @param[in] _list   a list value.
 * @param[in] _index  the index, from 0.
 * @return the value; NULL past the end, or for anything but a list.
 */
const struct dj_value*
d_value_list_get(
    const struct dj_value* _list,
    size_t                 _index
);

/**
 * @brief Adds a value at a list's end.
 *
 * @param[in,out] _list  a list value.
 * @return the new value, nothing until it is set; NULL if `_list` is no list
 *         or memory ran out.
 */
struct dj_value*
d_value_list_push(
    struct dj_value* _list
);

/**
 * @brief Removes a list's value at an index; the values after it move down.
 *
 * @param[in,out] _list   a list value.
 * @param[in]     _index  the index, from 0.
 * @return true, or false past the end or for anything but a list.
 */
bool
d_value_list_remove(
    struct dj_value* _list,
    size_t           _index
);

// 2.5    Tables
//------------------------------------------------------------------------------
// A key is text and may hold any byte; a pointer one of these returns stays
// valid until the table gains or loses a key.
/**
 * @brief How many keys a table holds.
 *
 * @param[in] _table  a table value.
 * @return the count; 0 for anything but a table.
 */
size_t
d_value_table_count(
    const struct dj_value* _table
);

/**
 * @brief A key's value, to change.
 *
 * @param[in,out] _table   a table value.
 * @param[in]     _key     the key.
 * @param[in]     _length  how many bytes it has.
 * @return the value; NULL when the key is absent, or for anything but a table.
 */
struct dj_value*
d_value_table_find(
    struct dj_value* _table,
    const char*      _key,
    size_t           _length
);

// as d_value_table_find, for reading a table that is const
/**
 * @brief A key's value, as d_value_table_find, for reading a table that is
 *        const.
 *
 * @param[in] _table   a table value.
 * @param[in] _key     the key.
 * @param[in] _length  how many bytes it has.
 * @return the value; NULL when the key is absent, or for anything but a table.
 */
const struct dj_value*
d_value_table_get(
    const struct dj_value* _table,
    const char*            _key,
    size_t                 _length
);

/**
 * @brief Finds a key's value, adding the key at the end of the order if it is
 *        not there.
 *
 * @param[in,out] _table   a table value.
 * @param[in]     _key     the key.
 * @param[in]     _length  how many bytes the key has.
 * @return the key's value, nothing if the key is new; NULL if `_table` is no
 *         table or memory ran out.
 */
struct dj_value*
d_value_table_insert(
    struct dj_value* _table,
    const char*      _key,
    size_t           _length
);

/**
 * @brief Removes a key and its value; no other key moves in the order.
 *
 * @param[in,out] _table   a table value.
 * @param[in]     _key     the key.
 * @param[in]     _length  how many bytes it has.
 * @return true, or false when the key is absent or for anything but a table.
 */
bool
d_value_table_delete(
    struct dj_value* _table,
    const char*      _key,
    size_t           _length
);

/**
 * @brief Steps through a table's keys in the order they were first inserted.
 *
 * @param[in]     _table       a table value.
 * @param[in,out] _cursor      0 to start; advanced by each call.
 * @param[out]    _out_key     the key.
 * @param[out]    _out_length  how many bytes it has.
 * @return the key's value, or NULL past the last key. A key deleted during
 *         the walk is skipped, and one inserted is reached.
 */
struct dj_value*
d_value_table_next(
    struct dj_value* _table,
    size_t*          _cursor,
    const char**     _out_key,
    size_t*          _out_length
);

// as d_value_table_next, for walking a table that is const
/**
 * @brief Steps through a table's keys, as d_value_table_next, for walking a
 *        table that is const.
 *
 * @param[in]     _table       a table value.
 * @param[in,out] _cursor      0 to start; advanced by each call.
 * @param[out]    _out_key     receives the key.
 * @param[out]    _out_length  receives how many bytes it has.
 * @return the key's value, or NULL past the last key.
 */
const struct dj_value*
d_value_table_walk(
    const struct dj_value* _table,
    size_t*                _cursor,
    const char**           _out_key,
    size_t*                _out_length
);

// 2.6    Comparison
//------------------------------------------------------------------------------
/**
 * @brief Reports whether two values are the same.
 *
 * @param[in] _a  one value.
 * @param[in] _b  the other.
 * @return true when their tags match and so do their contents: a list's
 *         values in order, a table's keys and values in order, a host's object
 *         by identity. An integer and a real are never the same value; a
 *         language that compares them by number uses d_value_equal_with.
 */
bool
d_value_equal(
    const struct dj_value* _a,
    const struct dj_value* _b
);

// D_VALUE_EQUAL_RECORD_ORDERED
//   constant: a flag of d_value_equal_with's. With it, two tables are equal
// only when their keys come in the same order; without it, a table's order is
// ignored, and keys are matched by name.
#define D_VALUE_EQUAL_RECORD_ORDERED 0x0001u

/**
 * @brief Compares two values by a language's own rule, walking lists and
 *        tables itself.
 *
 *   Two lists are equal when they hold as many values and each pair is equal.
 * Two tables are equal when they hold the same keys and each key's two values
 * are equal; with D_VALUE_EQUAL_RECORD_ORDERED, their keys must also come in
 * the same order. Every other pair - two scalars, a scalar and a list, a list
 * and a table, two hosts' objects - goes to `_scalar`, so the language
 * decides, for instance, that 1 equals 1.0, or that a list and a number cannot
 * be compared. The walk stops at the first pair that differs or fails, and
 * keeps its own stack, so depth is limited by memory, not by C's stack.
 *
 * @param[in] _a        one value.
 * @param[in] _b        the other.
 * @param[in] _scalar   the language's rule; NULL for d_value_equal's rule
 *                      on each pair `_scalar` would get, under which tags
 *                      must match. A table's order still follows `_flags`.
 * @param[in] _context  handed to `_scalar` unread.
 * @param[in] _flags    0, or D_VALUE_EQUAL_RECORD_ORDERED.
 * @return 1 when the values are equal, 0 when they are not, and -1 when
 *         `_scalar` failed on a pair or memory ran out.
 */
int
d_value_equal_with(
    const struct dj_value* _a,
    const struct dj_value* _b,
    dj_value_fn_equal      _scalar,
    void*                  _context,
    unsigned int           _flags
);

D_EXTERN_C_END

#endif  // RE_STD_HAS_INT64


#endif  // DJINTERP_C_UTIL_DVALUE_H
