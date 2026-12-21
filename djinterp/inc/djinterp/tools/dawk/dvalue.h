/*******************************************************************************
* djinterp [tools]                                                      dvalue.h
*
*   awk's scalar model, its conversion rules, and its associative arrays.
*     The subtlety here is not the representation but the comparison. A value
* that came from input and looks like a number compares numerically; a string
* constant of identical text does not. An uninitialised value is the empty
* string and zero at once. Those two rules, crossed against every tag, are the
* whole of section 4, and they are where reimplementations of awk fail.
*     One tag is added to the POSIX five. An extern value is an opaque pointer
* plus a callback yielding its text, so a host layer's tree node is a first
* class awk value and every builtin works on it unchanged.
*
* HOW TO USE
* ----------
*   dinterp's values: each is set, read as text or a number, and released:
*     struct dj_awk_value v;
*     d_awk_value_set_uninit(&v);
*     d_awk_value_set_input(&v, "10", 2);   // a numeric string
*     double n = d_awk_value_number(&v);
*     d_awk_value_free(&v);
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
* path:      /inc/djinterp/tools/dawk/dvalue.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.19
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES AND CONSTANTS
    -------------------
    1.  Constants
         1.  D_AWK_CONVFMT_DEFAULT
         2.  D_AWK_OFMT_DEFAULT
         3.  D_AWK_SUBSEP_DEFAULT
    2.  Types
         1.  dj_awk_value_tag
         2.  dj_awk_value
         3.  dj_awk_array
         4.  dj_awk_fn_extern_text
2.  SCALARS
    -------
    1.  Lifecycle
    2.  Assignment
    3.  Inspection
    4.  Conversion
    5.  Comparison
3.  ASSOCIATIVE ARRAYS
    ------------------
    1.  Lifecycle
    2.  Element access
    3.  Iteration
    4.  Subscripts
*/

#ifndef DJINTERP_TOOLS_DAWK_DVALUE_H
#define DJINTERP_TOOLS_DAWK_DVALUE_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t

#ifdef __cplusplus
extern "C"
{
#endif  // __cplusplus


//==============================================================================
// 1.  TYPES AND CONSTANTS
//==============================================================================
// the scalar tags, the opaque scalar and array handles, and the default
// formats a caller supplies when none has been set by the program.

// 1.1    Constants
//------------------------------------------------------------------------------
// 1.1.1
// D_AWK_CONVFMT_DEFAULT
//   constant: initial value of CONVFMT, the format used when a number is
// converted to a string other than for output.
#define D_AWK_CONVFMT_DEFAULT "%.6g"

// 1.1.2
// D_AWK_OFMT_DEFAULT
//   constant: initial value of OFMT, the format used when print converts a
// number to a string.
#define D_AWK_OFMT_DEFAULT "%.6g"

// 1.1.3
// D_AWK_SUBSEP_DEFAULT
//   constant: initial value of SUBSEP, the byte joining the parts of a
// multi-dimensional subscript.  POSIX specifies "\034".
#define D_AWK_SUBSEP_DEFAULT "\034"

// 1.2    Types
//------------------------------------------------------------------------------
// 1.2.1
// dj_awk_value_tag
//   enum: discriminates the scalar model.  STRNUM is the tag that carries
//   awk's comparison subtlety: it is text that came from input and has the
//   shape of a number, so it compares numerically where an identical STRING
//   would compare as text.  EXTERN is the host seam.
enum dj_awk_value_tag
{
    D_AWK_VAL_UNINIT = 0,
    D_AWK_VAL_STRING,
    D_AWK_VAL_NUMBER,
    D_AWK_VAL_STRNUM,
    D_AWK_VAL_ARRAY,
    D_AWK_VAL_EXTERN
};

// 1.2.2
// dj_awk_value
//   struct: one scalar or array cell.  Layout is private; use the accessors
//   in sections 2 and 3.
struct dj_awk_value;

// 1.2.3
// dj_awk_array
//   struct: an associative array.  Keys are byte strings and may contain any
//   byte, including the subscript separator.
struct dj_awk_array;

// 1.2.4
// dj_awk_fn_extern_text
//   type: yields the text of an extern value.  The returned buffer must stay
//   valid until the value is reassigned or released.
typedef const char*
(*dj_awk_fn_extern_text)(void*   _object,
                         void*   _user,
                         size_t* _out_length);


//==============================================================================
// 2.  SCALARS
//==============================================================================
// assignment decides the tag, and the tag decides the comparison.  The two
// text-assigning entry points differ in exactly that: d_awk_value_set_string
// always yields a STRING, while d_awk_value_set_input applies the numeric
// string test and may yield a STRNUM.

// 2.1    Lifecycle
//------------------------------------------------------------------------------
/**
 * @brief Allocates an uninitialised value.
 *
 * @return The new value, or NULL on failure.
 */
struct dj_awk_value*
d_awk_value_new(void);

/**
 * @brief Releases a value and its cached text.
 *
 * @note An array reached through a value is not released here, since assigning
 *       an array to a value does not transfer ownership of it.
 *
 * @param[in,out] _value  the value to release; may be NULL.
 */
void
d_awk_value_free(
    struct dj_awk_value* _value
);

// 2.2    Assignment
//------------------------------------------------------------------------------
// input-derived text - a field, a getline result, an ARGV or ENVIRON element,
// a split() result, FILENAME - goes through d_awk_value_set_input.  A string
// constant in the program text never does.
/**
 * @brief Resets a value to the uninitialised state.
 *
 * @param[in,out] _value  the value to reset.
 */
void
d_awk_value_set_uninit(
    struct dj_awk_value* _value
);

/**
 * @brief Assigns a numeric value.
 *
 * @param[in,out] _value   the value to assign to.
 * @param[in]     _number  the number to assign.
 */
void
d_awk_value_set_number(
    struct dj_awk_value* _value,
    double               _number
);

/**
 * @brief Assigns text that is never treated as numeric.
 *
 * @param[in,out] _value   the value to assign to.
 * @param[in]     _text    the bytes to assign.
 * @param[in]     _length  the number of bytes.
 * @return true if the assignment succeeded; false otherwise.
 */
bool
d_awk_value_set_string(
    struct dj_awk_value* _value,
    const char*          _text,
    size_t               _length
);

/**
 * @brief Assigns input-derived text, applying the numeric string test.
 *
 * @note Caution: Use this only for text that came from outside the program: a
 *       field, a getline result, an ARGV or ENVIRON element, a split() result,
 *       FILENAME.  A string constant assigned through here would compare
 *       numerically, which is precisely the bug this pair of entry points
 *       exists to prevent.
 *
 * @param[in,out] _value   the value to assign to.
 * @param[in]     _text    the bytes to assign.
 * @param[in]     _length  the number of bytes.
 * @return true if the assignment succeeded; false otherwise.
 */
bool
d_awk_value_set_input(
    struct dj_awk_value* _value,
    const char*          _text,
    size_t               _length
);

/**
 * @brief Assigns an opaque host object together with the callback yielding its
 *        text.
 *
 * @param[in,out] _value   the value to assign to.
 * @param[in]     _object  the host object.
 * @param[in]     _text    the callback yielding the object's text.
 * @param[in]     _user    opaque pointer passed back to the callback.
 */
void
d_awk_value_set_extern(
    struct dj_awk_value*  _value,
    void*                 _object,
    dj_awk_fn_extern_text _text,
    void*                 _user
);

/**
 * @brief Makes a value refer to an array.
 *
 * @param[in,out] _value  the value to assign to.
 * @param[in]     _array  the array to refer to; not owned by the value.
 * @return true if the assignment succeeded; false otherwise.
 */
bool
d_awk_value_set_array(
    struct dj_awk_value* _value,
    struct dj_awk_array* _array
);

/**
 * @brief Copies one value onto another.
 *
 * @note An extern value is copied by reference, since the host owns the object.
 *
 * @param[in,out] _target  the value to overwrite.
 * @param[in]     _source  the value to copy.
 * @return true if the copy succeeded; false otherwise.
 */
bool
d_awk_value_copy(
    struct dj_awk_value*       _target,
    const struct dj_awk_value* _source
);

// 2.3    Inspection
//------------------------------------------------------------------------------
/**
 * @brief The tag of a value.
 *
 * @param[in] _value  the value to inspect.
 * @return The tag, or D_AWK_VAL_UNINIT when the value is NULL.
 */
enum dj_awk_value_tag
d_awk_value_tag_of(
    const struct dj_awk_value* _value
);

/**
 * @brief The array a value refers to.
 *
 * @param[in] _value  the value to inspect.
 * @return The array, or NULL when the value does not refer to one.
 */
struct dj_awk_array*
d_awk_value_array_of(
    const struct dj_awk_value* _value
);

/**
 * @brief Reports the truth of a value in a boolean context.
 *
 * @note A numeric value is true when non-zero and a textual one when non-empty,
 *       so the field "0" read from input is false while the string constant "0"
 *       is true.  The tag decides, exactly as it does for comparison.
 *
 * @param[in] _value  the value to test.
 * @return true if the value is true in awk's sense; false otherwise.
 */
bool
d_awk_value_is_true(
    struct dj_awk_value* _value
);

// 2.4    Conversion
//------------------------------------------------------------------------------
// d_awk_value_text caches its result on the value, so the returned buffer is
// invalidated by the next assignment to that value.  An integral number
// converts as an integer whatever the format says, as POSIX requires.
/**
 * @brief The text of a value, rendering and caching it when necessary.
 *
 * @note Caution: The returned buffer belongs to the value and is invalidated by
 *       the next assignment to it.
 *
 * @param[in]  _value       the value to render.
 * @param[in]  _format      the format for a non-integral number; NULL selects
 *                          CONVFMT.
 * @param[out] _out_length  receives the length; may be NULL.
 * @return The text, never NULL.
 */
const char*
d_awk_value_text(
    struct dj_awk_value* _value,
    const char*          _format,
    size_t*              _out_length
);

/**
 * @brief The numeric value of a value.
 *
 * @param[in,out] _value  the value to convert.
 * @return The number, which is zero for text carrying no numeric prefix.
 */
double
d_awk_value_number(
    struct dj_awk_value* _value
);

/**
 * @brief Reports whether a whole byte string has awk's numeric shape.
 *
 * @param[in]  _text        the bytes to test.
 * @param[in]  _length      the number of bytes.
 * @param[out] _out_number  receives the value when the test passes; may be
 *                          NULL.
 * @return true if the whole string is a numeric string; false otherwise.
 */
bool
d_awk_looks_numeric(
    const char* _text,
    size_t      _length,
    double*     _out_number
);

/**
 * @brief Converts a byte string to a number using its longest numeric prefix.
 *
 * @param[in] _text    the bytes to convert.
 * @param[in] _length  the number of bytes.
 * @return The value of the prefix, or zero when there is none.
 */
double
d_awk_text_to_number(
    const char* _text,
    size_t      _length
);

/**
 * @brief Renders a number into a caller-supplied buffer.
 *
 * @note POSIX requires an integral value to convert as an integer whatever
 *       CONVFMT says, so the format applies only to values with a fractional
 *       part.
 *
 * @param[in]  _number    the value to render.
 * @param[in]  _format    the format to use for non-integral values; NULL
 *                        selects CONVFMT.
 * @param[out] _buffer    the destination.
 * @param[in]  _capacity  the size of the destination.
 * @return The number of bytes written, excluding the terminator.
 */
size_t
d_awk_number_to_text(
    double      _number,
    const char* _format,
    char*       _buffer,
    size_t      _capacity
);

// 2.5    Comparison
//------------------------------------------------------------------------------
// numeric when both operands are numeric, a numeric string, or uninitialised;
// otherwise textual, with any number converted through `_format`.
/**
 * @brief Compares two values under awk's rules.
 *
 * @note The comparison is numeric when both operands are numeric, a numeric
 *       string, or uninitialised, and textual otherwise.  So a field holding
 *       "10" equals the number 10, while the string constant "10" does not
 *       equal 10.5 - 0.5 by text even though it does by value.
 *
 * @param[in] _left    the left operand.
 * @param[in] _right   the right operand.
 * @param[in] _format  the format used to render a number for a textual
 *                     comparison.
 * @return A negative value, zero, or a positive value as the left operand
 *         orders before, equal to, or after the right.
 */
int
d_awk_value_compare(
    struct dj_awk_value* _left,
    struct dj_awk_value* _right,
    const char*          _format
);


//==============================================================================
// 3.  ASSOCIATIVE ARRAYS
//==============================================================================
// referencing an element creates it; testing membership does not.  That is an
// observable awk behaviour, not an implementation detail, so the two are
// separate entry points rather than one with a flag.

// 3.1    Lifecycle
//------------------------------------------------------------------------------
/**
 * @brief Allocates an empty array.
 *
 * @return The new array, or NULL on failure.
 */
struct dj_awk_array*
d_awk_array_new(void);

/**
 * @brief Releases an array and everything in it.
 *
 * @param[in,out] _array  the array to release; may be NULL.
 */
void
d_awk_array_free(
    struct dj_awk_array* _array
);

/**
 * @brief Removes every element, keeping the array itself.
 *
 * @param[in,out] _array  the array to empty.
 */
void
d_awk_array_clear(
    struct dj_awk_array* _array
);

/**
 * @brief The number of live elements.
 *
 * @param[in] _array  the array to measure.
 * @return The element count, or zero when the array is NULL.
 */
size_t
d_awk_array_count(
    const struct dj_awk_array* _array
);

// 3.2    Element access
//------------------------------------------------------------------------------
/**
 * @brief Locates an element, creating it uninitialised when absent.
 *
 * @param[in,out] _array   the array to search.
 * @param[in]     _key     the key bytes.
 * @param[in]     _length  the number of bytes.
 * @return The element, or NULL when it could not be created.
 */
struct dj_awk_value*
d_awk_array_lookup(
    struct dj_awk_array* _array,
    const char*          _key,
    size_t               _length
);

/**
 * @brief Locates an element without creating it.
 *
 * @note Caution: This is the `in` operator.  Referencing a subscript in any
 *       other context creates the element, which is what d_awk_array_lookup
 *       does; using the wrong one silently changes what a program observes.
 *
 * @param[in] _array   the array to search.
 * @param[in] _key     the key bytes.
 * @param[in] _length  the number of bytes.
 * @return The element, or NULL when it is absent.
 */
struct dj_awk_value*
d_awk_array_find(
    const struct dj_awk_array* _array,
    const char*                _key,
    size_t                     _length
);

/**
 * @brief Removes one element.
 *
 * @param[in,out] _array   the array to modify.
 * @param[in]     _key     the key bytes.
 * @param[in]     _length  the number of bytes.
 * @return true if an element was removed; false if none was present.
 */
bool
d_awk_array_delete(
    struct dj_awk_array* _array,
    const char*          _key,
    size_t               _length
);

// 3.3    Iteration
//------------------------------------------------------------------------------
// `_cursor` starts at zero and is advanced by each call.  Deleting during a
// walk is permitted; inserting during a walk is not.
/**
 * @brief Advances an iteration over the live elements.
 *
 * @param[in]  _array       the array to walk.
 * @param[in]  _cursor      the walk position; start at zero.
 * @param[out] _out_key     receives the key; may be NULL.
 * @param[out] _out_length  receives the key length; may be NULL.
 * @param[out] _out_value   receives the element; may be NULL.
 * @return true if an element was produced; false at the end of the walk.
 */
bool
d_awk_array_next(
    const struct dj_awk_array* _array,
    size_t*                    _cursor,
    const char**               _out_key,
    size_t*                    _out_length,
    struct dj_awk_value**      _out_value
);

// 3.4    Subscripts
//------------------------------------------------------------------------------
/**
 * @brief Joins the parts of a multi-dimensional subscript with SUBSEP.
 *
 * @param[out] _buffer    the destination.
 * @param[in]  _capacity  the size of the destination.
 * @param[in]  _parts     the part strings.
 * @param[in]  _lengths   the length of each part.
 * @param[in]  _count     the number of parts.
 * @param[in]  _subsep    the separator; NULL selects the POSIX default.
 * @return The number of bytes the joined key needs, excluding the terminator.
 *         A result at or above `_capacity` means the buffer was too small and
 *         the contents are truncated.
 */
size_t
d_awk_subscript_join(
    char*              _buffer,
    size_t             _capacity,
    const char* const* _parts,
    const size_t*      _lengths,
    size_t             _count,
    const char*        _subsep
);

#ifdef __cplusplus
}
#endif  // __cplusplus


#endif  // DJINTERP_TOOLS_DAWK_DVALUE_H
