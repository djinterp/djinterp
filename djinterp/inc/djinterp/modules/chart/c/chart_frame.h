/*******************************************************************************
* djinterp [chart]                                                 chart_frame.h
*
* The data of a chart: a table of columns, each with a name, all of one length.
*   A column is of numbers, of times or of names. A number is a real, and one
* that is not a number is missing; a time is seconds since 1970 began, by UTC; a
* name is one of the column's names, held once each, in the order they are met
* or the one they are put in.
*   What can not be done to one is said in it, and a chart that is given it then
* says the same: a program that does not look at what each call gives still
* hears of it.
*   A program gives a column from its own memory, whatever that is laid out as:
* an array, or a member of each struct in one, of any of C's numbers, of truths
* or of texts. It is copied, so a frame outlives what it was made from. What a
* step makes of a frame is a frame.
*
* HOW TO USE
* ----------
*     struct sale { const char* region; int year; double units; };
*
*     struct dj_chart_frame frame;
*
*     d_chart_frame_init(&frame);
*
*     // a member of each struct: where the first is, and how far the next
*     d_chart_frame_add(&frame, "region", D_CHART_FROM_TEXT,
*                       &sales[0].region, sizeof(sales[0]), count);
*     d_chart_frame_add(&frame, "units", D_CHART_FROM_DOUBLE,
*                       &sales[0].units, sizeof(sales[0]), count);
*     ...
*
*     d_chart_frame_release(&frame);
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
* path:      /inc/djinterp/modules/chart/c/chart_frame.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  A FRAME
    -------
    1.  The types
         1.  dj_chart_type
         2.  dj_chart_from
         3.  D_CHART_NO_NAME
         4.  dj_chart_column
         5.  dj_chart_frame
    2.  Its life
         1.  d_chart_frame_init
         2.  d_chart_frame_release
         3.  d_chart_frame_undo
    3.  Columns of a program's
         1.  d_chart_frame_add
         2.  d_chart_frame_is_time
         3.  d_chart_frame_label
         4.  d_chart_frame_order
    4.  Columns that are made
         1.  d_chart_frame_numbers
         2.  d_chart_frame_codes
         3.  d_chart_frame_code
2.  READING ONE
    -----------
    1.  A column
         1.  d_chart_frame_find
         2.  d_chart_frame_need
    2.  A row of it
         1.  d_chart_missing
         2.  d_chart_is_number
         3.  d_chart_column_value
         4.  d_chart_column_count
         5.  d_chart_column_name
    3.  Some of its rows
         1.  d_chart_frame_take
*/

#ifndef DJINTERP_C_CHART_FRAME_H
#define DJINTERP_C_CHART_FRAME_H 1

// std
#include <math.h>     // HUGE_VAL
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "../../../c/djinterp.h"          // framework root
#include "../../../c/text/text_intern.h"  // dj_text_intern
#include "./chart_fault.h"                // dj_chart_fault
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  A FRAME
//==============================================================================

// 1.1    The types
//------------------------------------------------------------------------------
// 1.1.1
// dj_chart_type
//   enum: what a column is of.
enum dj_chart_type
{
    D_CHART_NUMBER = 0,  // how much
    D_CHART_TIME   = 1,  // when: seconds since 1970 began, by UTC
    D_CHART_NAME   = 2   // which: one of some names
};

// 1.1.2
// dj_chart_from
//   enum: what a program has a column in.
enum dj_chart_from
{
    D_CHART_FROM_DOUBLE = 0,
    D_CHART_FROM_FLOAT  = 1,
    D_CHART_FROM_INT8   = 2,
    D_CHART_FROM_INT16  = 3,
    D_CHART_FROM_INT32  = 4,
    D_CHART_FROM_INT64  = 5,
    D_CHART_FROM_UINT8  = 6,
    D_CHART_FROM_UINT16 = 7,
    D_CHART_FROM_UINT32 = 8,
    D_CHART_FROM_UINT64 = 9,
    D_CHART_FROM_BOOL   = 10,  // "no" and "yes", names
    D_CHART_FROM_TEXT   = 11   // const char*, terminated; NULL for none
};

// 1.1.3
// D_CHART_NO_NAME
//   constant: the code of a name that is missing.
#define D_CHART_NO_NAME ((uint32_t)-1)

// 1.1.4
// dj_chart_column
//   struct: a column. What it holds is its frame's.
struct dj_chart_column
{
    const char*            name;     // what a program calls it
    const char*            label;    // what a person does: the same, unless it
                                     // is said
    enum dj_chart_type     type;
    double*                numbers;  // of numbers and of times, one a row; not
                                     // a number where there is none
    uint32_t*              codes;    // of names, which of them; D_CHART_NO_NAME
                                     // where there is none
    struct dj_text_intern* names;    // the names, by their codes
};

// 1.1.5
// dj_chart_frame
//   struct: a table of them, all of one length.
struct dj_chart_frame
{
    struct dj_chart_column* columns;
    uint32_t                count;  // how many columns
    uint32_t                room;   // how many there is memory for
    uint32_t                rows;
    struct dj_text_intern*  words;  // what the columns are called
    struct dj_chart_fault   fault;  // what was wrong first, if anything was;
                                    // d_chart_fault_init says it is dealt with
};

// 1.2    Its life
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief Begins with no columns, and no memory.
 *
 * @param[out] _frame  the frame.
 */
void
d_chart_frame_init(
    struct dj_chart_frame* _frame
);

// 1.2.2
/**
 * @brief Frees a frame's memory, and leaves it empty.
 *
 * @param[in,out] _frame  the frame.
 */
void
d_chart_frame_release(
    struct dj_chart_frame* _frame
);

// 1.2.3
/**
 * @brief Frees what a frame has, where it could not be made, and leaves in it
 *        what was wrong.
 *
 * @param[in,out] _frame  the frame.
 * @return false, always, for the function that was making it to give in its
 *         turn.
 */
bool
d_chart_frame_undo(
    struct dj_chart_frame* _frame
);

// 1.3    Columns of a program's
//------------------------------------------------------------------------------
// 1.3.1
/**
 * @brief Adds a column, copied from where a program has it.
 *
 * @param[in,out] _frame   the frame.
 * @param[in]     _name    what it is called, terminated; another than any there
 *                         is.
 * @param[in]     _from    what it is there.
 * @param[in]     _first   the first of it; may be NULL only for no rows.
 * @param[in]     _stride  how many bytes on the next one is; 0 for one after
 *                         another.
 * @param[in]     _rows    how many there are: as many as the others have.
 * @return true, or false where it could not be, the frame as it was.
 */
bool
d_chart_frame_add(
    struct dj_chart_frame* _frame,
    const char*            _name,
    enum dj_chart_from     _from,
    const void*            _first,
    size_t                 _stride,
    size_t                 _rows
);

// 1.3.2
/**
 * @brief Says that a column of numbers is one of times.
 *
 * @param[in,out] _frame  the frame.
 * @param[in]     _name   which.
 * @return true, or false where there is no such column, or it is of names.
 */
bool
d_chart_frame_is_time(
    struct dj_chart_frame* _frame,
    const char*            _name
);

// 1.3.3
/**
 * @brief Says what a column is called by a person.
 *
 * @param[in,out] _frame  the frame.
 * @param[in]     _name   which.
 * @param[in]     _label  what they call it, terminated, with its unit: "Weight,
 *                        kg"; "" for nothing.
 * @return true, or false where there is no such column, or no memory.
 */
bool
d_chart_frame_label(
    struct dj_chart_frame* _frame,
    const char*            _name,
    const char*            _label
);

// 1.3.4
/**
 * @brief Puts the names of a column in an order: those that are given first,
 *        and then the rest in the order they had.
 *
 * @param[in,out] _frame  the frame.
 * @param[in]     _name   which.
 * @param[in]     _names  the names, terminated. One that is in no row is one of
 *                        them all the same.
 * @param[in]     _count  how many.
 * @return true, or false where there is no such column of names, or no memory.
 */
bool
d_chart_frame_order(
    struct dj_chart_frame* _frame,
    const char*            _name,
    const char* const*     _names,
    uint32_t               _count
);

// 1.4    Columns that are made
//------------------------------------------------------------------------------
// 1.4.1
/**
 * @brief Adds a column of numbers to be written, each of them missing yet.
 *
 * @param[in,out] _frame  the frame.
 * @param[in]     _name   what it is called.
 * @param[in]     _type   D_CHART_NUMBER or D_CHART_TIME.
 * @param[in]     _rows   how many rows: as many as the others have.
 * @return them, one a row, until the frame has another column; NULL where they
 *         could not be, and why.
 */
double*
d_chart_frame_numbers(
    struct dj_chart_frame* _frame,
    const char*            _name,
    enum dj_chart_type     _type,
    uint32_t               _rows
);

// 1.4.2
/**
 * @brief Adds a column of names to be written, each of them missing yet.
 *
 * @param[in,out] _frame  the frame.
 * @param[in]     _name   what it is called.
 * @param[in]     _like   a column whose names it has; NULL for none yet.
 * @param[in]     _rows   how many rows: as many as the others have.
 * @return their codes, one a row, until the frame has another column; NULL
 *         where they could not be, and why.
 */
uint32_t*
d_chart_frame_codes(
    struct dj_chart_frame*        _frame,
    const char*                   _name,
    const struct dj_chart_column* _like,
    uint32_t                      _rows
);

// 1.4.3
/**
 * @brief The code of a name in the column added last, which has it from then
 *        on.
 *
 * @param[in,out] _frame  the frame.
 * @param[in]     _text   the name.
 * @param[in]     _size   its length in bytes.
 * @return it; D_CHART_NO_NAME without memory, or for a column that is not of
 *         names.
 */
uint32_t
d_chart_frame_code(
    struct dj_chart_frame* _frame,
    const char*            _text,
    size_t                 _size
);


//==============================================================================
// 2.  READING ONE
//==============================================================================

// 2.1    A column
//------------------------------------------------------------------------------
// 2.1.1
/**
 * @brief Finds a column.
 *
 * @param[in] _frame  the frame.
 * @param[in] _name   what it is called.
 * @return it, until the frame has another; NULL for none.
 */
const struct dj_chart_column*
d_chart_frame_find(
    const struct dj_chart_frame* _frame,
    const char*                  _name
);

// 2.1.2
/**
 * @brief Finds a column that there has to be, and says what there is where it
 *        is not.
 *
 * @param[in]     _frame  the frame.
 * @param[in]     _name   what it is called.
 * @param[in,out] _fault  receives why, where it could not be done; may be NULL.
 * @return it, until the frame has another; NULL for none, and why.
 */
const struct dj_chart_column*
d_chart_frame_need(
    const struct dj_chart_frame* _frame,
    const char*                  _name,
    struct dj_chart_fault*       _fault
);

// 2.2    A row of it
//------------------------------------------------------------------------------
// 2.2.1
/**
 * @brief No number: what is missing.
 *
 * @return one that is not a number.
 */
D_STATIC_INLINE
double
d_chart_missing(void)
{
    return HUGE_VAL - HUGE_VAL;
}

// 2.2.2
/**
 * @brief Whether a number is one, and has an end.
 *
 * @param[in] _value  the number.
 * @return false for one that is missing, or infinite.
 */
D_STATIC_INLINE
bool
d_chart_is_number(
    double _value
)
{
    return ( (_value - _value) == 0.0 );
}

// 2.2.3
/**
 * @brief What a column has in a row, as a number: a name as its code.
 *
 * @param[in] _column  the column.
 * @param[in] _row     which row; there is one such.
 * @return it; not a number where it is missing.
 */
D_STATIC_INLINE
double
d_chart_column_value(
    const struct dj_chart_column* _column,
    uint32_t                      _row
)
{
    if (_column->numbers)
    {
        return _column->numbers[_row];
    }

    return (_column->codes[_row] != D_CHART_NO_NAME)
           ? (double)_column->codes[_row]
           : d_chart_missing();
}

// 2.2.4
/**
 * @brief How many names a column has.
 *
 * @param[in] _column  the column.
 * @return it, those that are in no row too; 0 for a column of numbers.
 */
D_STATIC_INLINE
uint32_t
d_chart_column_count(
    const struct dj_chart_column* _column
)
{
    return (_column->names)
           ? (uint32_t)d_text_intern_count(_column->names)
           : 0u;
}

// 2.2.5
/**
 * @brief One of a column's names.
 *
 * @param[in] _column  the column.
 * @param[in] _code    which, from 0.
 * @return it, terminated; "" where it is missing.
 */
D_STATIC_INLINE
const char*
d_chart_column_name(
    const struct dj_chart_column* _column,
    uint32_t                      _code
)
{
    return (_code < d_chart_column_count(_column)) ? d_text_intern_text(
                                                         _column->names,
                                                         _code) : "";
}

// 2.3    Some of its rows
//------------------------------------------------------------------------------
// 2.3.1
/**
 * @brief Makes a frame of some rows of another, in an order.
 *
 * @param[in,out] _out    an empty frame.
 * @param[in]     _from   the other.
 * @param[in]     _rows   which rows; NULL for the first of them.
 * @param[in]     _count  how many.
 * @return true, or false without memory, and _out empty.
 */
bool
d_chart_frame_take(
    struct dj_chart_frame*       _out,
    const struct dj_chart_frame* _from,
    const uint32_t*              _rows,
    uint32_t                     _count
);

D_EXTERN_C_END


#endif  // DJINTERP_C_CHART_FRAME_H
