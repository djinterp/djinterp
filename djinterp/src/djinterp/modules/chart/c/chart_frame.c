/*******************************************************************************
* djinterp [chart]                                                 chart_frame.c
*
*   Columns of numbers, times and names (chart_frame.h).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/chart/c/chart_frame.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.26
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/chart/c/chart_frame.h"  // its header
// std
#include <stdlib.h>  // free, malloc, realloc
#include <string.h>  // memcpy, strcmp, strlen
// djinterp
#include "../../../../../inc/djinterp/c/text/text_distance.h"  // d_text_distance


//==============================================================================
// 1.  A FRAME
//==============================================================================

/*
d_chart_frame_init
  Memory comes with the first column.
*/
void
d_chart_frame_init(
    struct dj_chart_frame* _frame
)
{
    _frame->columns = NULL;
    _frame->count   = 0u;
    _frame->room    = 0u;
    _frame->rows    = 0u;
    _frame->words   = NULL;
    d_chart_fault_init(&_frame->fault);

    return;
}

/**
 * @brief Frees what a column holds.
 *
 * @param[in,out] _column  the column.
 */
static
void
d_internal_chart_column_release(
    struct dj_chart_column* _column
)
{
    free(_column->numbers);
    free(_column->codes);
    d_text_intern_free(_column->names);

    return;
}

/*
d_chart_frame_release
  Every column, and then the words.
*/
void
d_chart_frame_release(
    struct dj_chart_frame* _frame
)
{
    for (uint32_t at = 0u; at < _frame->count; ++at)
    {
        d_internal_chart_column_release(&_frame->columns[at]);
    }

    free(_frame->columns);
    d_text_intern_free(_frame->words);
    d_chart_frame_init(_frame);

    return;
}

/*
d_chart_frame_undo
  A frame with no columns, and why.
*/
bool
d_chart_frame_undo(
    struct dj_chart_frame* _frame
)
{
    const struct dj_chart_fault fault = _frame->fault;

    d_chart_frame_release(_frame);
    _frame->fault = fault;

    return false;
}

/**
 * @brief Whether a frame can have a column more, and says why it can not.
 *
 * @param[in,out] _frame  the frame.
 * @param[in]     _name   what it is called.
 * @param[in]     _rows   how many rows it has.
 * @return true if so.
 */
static
bool
d_internal_chart_frame_fits(
    struct dj_chart_frame* _frame,
    const char*            _name,
    size_t                 _rows
)
{
    if ( (!_name) ||
         (_name[0] == 0) )
    {
        return d_chart_fault_say(&_frame->fault,
                                 D_CHART_FAULT_ASK,
                                 "a column needs a name");
    }

    if (d_chart_frame_find(_frame,
                           _name))
    {
        return d_chart_fault_say(&_frame->fault,
                                 D_CHART_FAULT_ASK,
                                 "there is a column '%.60s' already",
                                 _name);
    }

    if ( (_rows >= (size_t)D_CHART_NO_NAME) ||
         ( (_frame->count > 0u) &&
           (_rows != (size_t)_frame->rows) ) )
    {
        return d_chart_fault_say(
                   &_frame->fault,
                   D_CHART_FAULT_ASK,
                   "column '%.60s' has %.0f rows, and the others %.0f",
                   _name,
                   (double)_rows,
                   (double)_frame->rows);
    }

    return true;
}

/**
 * @brief A column added to a frame, empty of rows.
 *
 * @param[in,out] _frame  the frame.
 * @param[in]     _name   what it is called.
 * @param[in]     _type   what it is of.
 * @param[in]     _rows   how many rows it has.
 * @return it, its rows to be written; NULL where it could not be, and why.
 */
static
struct dj_chart_column*
d_internal_chart_frame_new(
    struct dj_chart_frame* _frame,
    const char*            _name,
    enum dj_chart_type     _type,
    size_t                 _rows
)
{
    if (!d_internal_chart_frame_fits(_frame,
                                     _name,
                                     _rows))
    {
        return NULL;
    }

    if (_frame->count == _frame->room)
    {
        const uint32_t          room =
            (_frame->room == 0u) ? 8u : (_frame->room * 2u);
        struct dj_chart_column* more = (struct dj_chart_column*)realloc(
            _frame->columns,
            (size_t)room * sizeof(struct dj_chart_column));

        if (!more)
        {
            (void)d_chart_fault_memory(&_frame->fault);

            return NULL;
        }

        _frame->columns = more;
        _frame->room    = room;
    }

    _frame->words = (_frame->words) ? _frame->words : d_text_intern_new();

    const uint32_t          word   =
        (_frame->words) ? d_text_intern_add(_frame->words,
                                            _name,
                                            strlen(_name)) : D_TEXT_INTERN_NONE;
    struct dj_chart_column* column = &_frame->columns[_frame->count];

    column->name    = (word != D_TEXT_INTERN_NONE) ? d_text_intern_text(
                                                         _frame->words,
                                                         word) : NULL;
    column->label   = column->name;
    column->type    = _type;
    column->numbers = NULL;
    column->codes   = NULL;
    column->names   = NULL;

    // a row of one, so that no rows are still a column
    const size_t rows = (_rows > 0u) ? _rows : 1u;

    if (_type == D_CHART_NAME)
    {
        column->codes = (uint32_t*)malloc(rows * sizeof(uint32_t));
        column->names = d_text_intern_new();
    }
    else
    {
        column->numbers = (double*)malloc(rows * sizeof(double));
    }

    if ( (!column->name) ||
         ( (!column->numbers) &&
           ( (!column->codes) ||
             (!column->names) ) ) )
    {
        d_internal_chart_column_release(column);
        (void)d_chart_fault_memory(&_frame->fault);

        return NULL;
    }

    _frame->rows = (uint32_t)_rows;
    ++_frame->count;

    return column;
}

/**
 * @brief One of C's numbers, as a real.
 *
 * @param[in] _from  which it is; none of truths and texts.
 * @param[in] _at    where it is.
 * @return it.
 */
static
double
d_internal_chart_number(
    enum dj_chart_from _from,
    const void*        _at
)
{
    union
    {
        double   real;
        float    single;
        int8_t   i8;
        int16_t  i16;
        int32_t  i32;
        int64_t  i64;
        uint8_t  u8;
        uint16_t u16;
        uint32_t u32;
        uint64_t u64;
    } held;

    // copied, for a member of a packed struct need not be where its type would
    // be
    switch (_from)
    {
        case D_CHART_FROM_FLOAT:
            memcpy(&held.single,
                   _at,
                   sizeof(held.single));

            return (double)held.single;

        case D_CHART_FROM_INT8:
            memcpy(&held.i8,
                   _at,
                   sizeof(held.i8));

            return (double)held.i8;

        case D_CHART_FROM_INT16:
            memcpy(&held.i16,
                   _at,
                   sizeof(held.i16));

            return (double)held.i16;

        case D_CHART_FROM_INT32:
            memcpy(&held.i32,
                   _at,
                   sizeof(held.i32));

            return (double)held.i32;

        case D_CHART_FROM_INT64:
            memcpy(&held.i64,
                   _at,
                   sizeof(held.i64));

            return (double)held.i64;

        case D_CHART_FROM_UINT8:
            memcpy(&held.u8,
                   _at,
                   sizeof(held.u8));

            return (double)held.u8;

        case D_CHART_FROM_UINT16:
            memcpy(&held.u16,
                   _at,
                   sizeof(held.u16));

            return (double)held.u16;

        case D_CHART_FROM_UINT32:
            memcpy(&held.u32,
                   _at,
                   sizeof(held.u32));

            return (double)held.u32;

        case D_CHART_FROM_UINT64:
            memcpy(&held.u64,
                   _at,
                   sizeof(held.u64));

            return (double)held.u64;

        case D_CHART_FROM_DOUBLE:
        case D_CHART_FROM_BOOL:
        case D_CHART_FROM_TEXT:
        default:
            memcpy(&held.real,
                   _at,
                   sizeof(held.real));

            return held.real;
    }
}

// WIDTHS
//   constant: how many bytes each of dj_chart_from is.
static const size_t WIDTHS[12] =
    { sizeof(double), sizeof(float), sizeof(int8_t), sizeof(int16_t),
      sizeof(int32_t), sizeof(int64_t), sizeof(uint8_t), sizeof(uint16_t),
      sizeof(uint32_t), sizeof(uint64_t), sizeof(bool), sizeof(const char*) };

/**
 * @brief Takes back the column added last.
 *
 * @param[in,out] _frame  the frame.
 */
static
void
d_internal_chart_frame_drop(
    struct dj_chart_frame* _frame
)
{
    --_frame->count;
    d_internal_chart_column_release(&_frame->columns[_frame->count]);

    return;
}

/*
d_chart_frame_add
  A row at a time, from wherever it is.
*/
bool
d_chart_frame_add(
    struct dj_chart_frame* _frame,
    const char*            _name,
    enum dj_chart_from     _from,
    const void*            _first,
    size_t                 _stride,
    size_t                 _rows
)
{
    const bool named = ( (_from == D_CHART_FROM_BOOL) ||
                         (_from == D_CHART_FROM_TEXT) );

    if ( ((uint32_t)_from > (uint32_t)D_CHART_FROM_TEXT) ||
         ( (!_first) &&
           (_rows > 0u) ) )
    {
        return d_chart_fault_say(&_frame->fault,
                                 D_CHART_FAULT_ASK,
                                 "column '%.60s' is from nowhere",
                                 (_name) ? _name : "");
    }

    struct dj_chart_column* column = d_internal_chart_frame_new(
        _frame,
        _name,
        (named) ? D_CHART_NAME : D_CHART_NUMBER,
        _rows);

    if (!column)
    {
        return false;
    }

    const size_t stride = (_stride > 0u) ? _stride : WIDTHS[_from];
    const char*  at     = (const char*)_first;

    if (_from == D_CHART_FROM_BOOL)
    {
        // both of them, and in this order, whatever comes first
        if ( (d_text_intern_add(column->names,
                                "no",
                                2u) != 0u) ||
             (d_text_intern_add(column->names,
                                "yes",
                                3u) != 1u) )
        {
            d_internal_chart_frame_drop(_frame);

            return d_chart_fault_memory(&_frame->fault);
        }
    }

    for (size_t row = 0u; row < _rows; ++row, at += stride)
    {
        if (!named)
        {
            column->numbers[row] = d_internal_chart_number(_from,
                                                           at);
        }
        else if (_from == D_CHART_FROM_BOOL)
        {
            bool truth;

            memcpy(&truth,
                   at,
                   sizeof(truth));
            column->codes[row] = (truth) ? 1u : 0u;
        }
        else
        {
            const char* text;

            memcpy(&text,
                   at,
                   sizeof(text));
            column->codes[row] =
                (text) ? d_text_intern_add(column->names,
                                           text,
                                           strlen(text)) : D_CHART_NO_NAME;

            if ( (text) &&
                 (column->codes[row] == D_TEXT_INTERN_NONE) )
            {
                d_internal_chart_frame_drop(_frame);

                return d_chart_fault_memory(&_frame->fault);
            }
        }
    }

    return true;
}

/**
 * @brief A column of a frame that may be changed.
 *
 * @param[in,out] _frame  the frame.
 * @param[in]     _name   which.
 * @return it; NULL where there is none, and why.
 */
static
struct dj_chart_column*
d_internal_chart_frame_own(
    struct dj_chart_frame* _frame,
    const char*            _name
)
{
    const struct dj_chart_column* found = d_chart_frame_need(_frame,
                                                             _name,
                                                             &_frame->fault);

    return (found) ? &_frame->columns[found - _frame->columns] : NULL;
}

/*
d_chart_frame_is_time
  Its numbers stay as they are.
*/
bool
d_chart_frame_is_time(
    struct dj_chart_frame* _frame,
    const char*            _name
)
{
    struct dj_chart_column* column = d_internal_chart_frame_own(_frame,
                                                                _name);

    if (!column)
    {
        return false;
    }

    if (column->type == D_CHART_NAME)
    {
        return d_chart_fault_say(&_frame->fault,
                                 D_CHART_FAULT_TYPE,
                                 "column '%.60s' is of names, and not of times",
                                 _name);
    }

    column->type = D_CHART_TIME;

    return true;
}

/*
d_chart_frame_label
  Kept with the columns' names.
*/
bool
d_chart_frame_label(
    struct dj_chart_frame* _frame,
    const char*            _name,
    const char*            _label
)
{
    struct dj_chart_column* column = d_internal_chart_frame_own(_frame,
                                                                _name);

    if (!column)
    {
        return false;
    }

    const uint32_t word = d_text_intern_add(_frame->words,
                                            _label,
                                            strlen(_label));

    if (word == D_TEXT_INTERN_NONE)
    {
        return d_chart_fault_memory(&_frame->fault);
    }

    column->label = d_text_intern_text(_frame->words,
                                       word);

    return true;
}

/*
d_chart_frame_order
  Their codes are the order, so they are given anew.
*/
bool
d_chart_frame_order(
    struct dj_chart_frame* _frame,
    const char*            _name,
    const char* const*     _names,
    uint32_t               _count
)
{
    struct dj_chart_column* column = d_internal_chart_frame_own(_frame,
                                                                _name);

    if (!column)
    {
        return false;
    }

    if (column->type != D_CHART_NAME)
    {
        return d_chart_fault_say(&_frame->fault,
                                 D_CHART_FAULT_TYPE,
                                 "column '%.60s' is not of names",
                                 _name);
    }

    const uint32_t         had   = d_chart_column_count(column);
    struct dj_text_intern* names = d_text_intern_new();
    uint32_t*              now   =
        (uint32_t*)malloc(((size_t)had + 1u) * sizeof(uint32_t));
    bool                   made  = ( (names) &&
                                     (now) );

    for (uint32_t at = 0u; ( (made) &&
                             (at < _count) ); ++at)
    {
        made = (d_text_intern_add(names,
                                  _names[at],
                                  strlen(_names[at])) != D_TEXT_INTERN_NONE);
    }

    for (uint32_t at = 0u; ( (made) &&
                             (at < had) ); ++at)
    {
        now[at] = d_text_intern_add(names,
                                    d_text_intern_text(column->names,
                                                       at),
                                    d_text_intern_length(column->names,
                                                         at));
        made    = (now[at] != D_TEXT_INTERN_NONE);
    }

    if (!made)
    {
        d_text_intern_free(names);
        free(now);

        return d_chart_fault_memory(&_frame->fault);
    }

    for (uint32_t row = 0u; row < _frame->rows; ++row)
    {
        column->codes[row] =
            (column->codes[row] < had)
            ? now[column->codes[row]]
            : D_CHART_NO_NAME;
    }

    free(now);
    d_text_intern_free(column->names);
    column->names = names;

    return true;
}

/*
d_chart_frame_numbers
  For a step to fill.
*/
double*
d_chart_frame_numbers(
    struct dj_chart_frame* _frame,
    const char*            _name,
    enum dj_chart_type     _type,
    uint32_t               _rows
)
{
    struct dj_chart_column* column = d_internal_chart_frame_new(
        _frame,
        _name,
        (_type == D_CHART_TIME) ? D_CHART_TIME : D_CHART_NUMBER,
        _rows);

    if (!column)
    {
        return NULL;
    }

    for (uint32_t row = 0u; row < _rows; ++row)
    {
        column->numbers[row] = d_chart_missing();
    }

    return column->numbers;
}

/*
d_chart_frame_codes
  With the names of another, a code is the same in both.
*/
uint32_t*
d_chart_frame_codes(
    struct dj_chart_frame*        _frame,
    const char*                   _name,
    const struct dj_chart_column* _like,
    uint32_t                      _rows
)
{
    struct dj_chart_column* column = d_internal_chart_frame_new(_frame,
                                                                _name,
                                                                D_CHART_NAME,
                                                                _rows);

    if (!column)
    {
        return NULL;
    }

    const uint32_t count = (_like) ? d_chart_column_count(_like) : 0u;

    for (uint32_t at = 0u; at < count; ++at)
    {
        if (d_text_intern_add(column->names,
                              d_text_intern_text(_like->names,
                                                 at),
                              d_text_intern_length(_like->names,
                                                   at)) != at)
        {
            d_internal_chart_frame_drop(_frame);
            (void)d_chart_fault_memory(&_frame->fault);

            return NULL;
        }
    }

    for (uint32_t row = 0u; row < _rows; ++row)
    {
        column->codes[row] = D_CHART_NO_NAME;
    }

    return column->codes;
}

/*
d_chart_frame_code
  Once each.
*/
uint32_t
d_chart_frame_code(
    struct dj_chart_frame* _frame,
    const char*            _text,
    size_t                 _size
)
{
    const bool     named =
        ( (_frame->count > 0u) &&
          (_frame->columns[_frame->count - 1u].type == D_CHART_NAME) );
    const uint32_t code  = (named) ? d_text_intern_add(
        _frame->columns[_frame->count - 1u].names,
        _text,
        _size) : D_TEXT_INTERN_NONE;

    return (code != D_TEXT_INTERN_NONE) ? code : D_CHART_NO_NAME;
}


//==============================================================================
// 2.  READING ONE
//==============================================================================

/*
d_chart_frame_find
  One after another: there are few.
*/
const struct dj_chart_column*
d_chart_frame_find(
    const struct dj_chart_frame* _frame,
    const char*                  _name
)
{
    for (uint32_t at = 0u; ( (_name) &&
                             (at < _frame->count) ); ++at)
    {
        if (strcmp(_frame->columns[at].name,
                   _name) == 0)
        {
            return &_frame->columns[at];
        }
    }

    return NULL;
}

/*
d_chart_frame_need
  The nearest name there is is what was meant, as a rule.
*/
const struct dj_chart_column*
d_chart_frame_need(
    const struct dj_chart_frame* _frame,
    const char*                  _name,
    struct dj_chart_fault*       _fault
)
{
    const struct dj_chart_column* found = d_chart_frame_find(_frame,
                                                             _name);
    const char*                   name  = (_name) ? _name : "";
    const struct dj_chart_column* like  = NULL;
    size_t                        least = (strlen(name) / 2u) + 1u;

    if (found)
    {
        return found;
    }

    for (uint32_t at = 0u; at < _frame->count; ++at)
    {
        const char*  other = _frame->columns[at].name;
        const size_t away  = d_text_distance(name,
                                             strlen(name),
                                             other,
                                             strlen(other),
                                             D_TEXT_DISTANCE_FOLD_CASE,
                                             least);

        like  = (away < least) ? &_frame->columns[at] : like;
        least = (away < least) ? away : least;
    }

    if (like)
    {
        (void)d_chart_fault_say(_fault,
                                D_CHART_FAULT_COLUMN,
                                "there is no column '%.60s'; there is '%.60s'",
                                name,
                                like->name);
    }
    else if (_frame->count > 0u)
    {
        (void)d_chart_fault_say(
                  _fault,
                  D_CHART_FAULT_COLUMN,
                  "there is no column '%.60s'; the first of %u is '%.60s'",
                  name,
                  (unsigned)_frame->count,
                  _frame->columns[0].name);
    }
    else
    {
        (void)d_chart_fault_say(_fault,
                                D_CHART_FAULT_COLUMN,
                                "there is no column '%.60s', nor any",
                                name);
    }

    return NULL;
}

/*
d_chart_frame_take
  Every column, its names and what it is called with it.
*/
bool
d_chart_frame_take(
    struct dj_chart_frame*       _out,
    const struct dj_chart_frame* _from,
    const uint32_t*              _rows,
    uint32_t                     _count
)
{
    for (uint32_t at = 0u; at < _from->count; ++at)
    {
        const struct dj_chart_column* column  = &_from->columns[at];
        const bool                    named   = (column->type == D_CHART_NAME);
        uint32_t*                     codes   = (named) ? d_chart_frame_codes(
                                                              _out,
                                                              column->name,
                                                              column,
                                                              _count) : NULL;
        double*                       numbers =
            (named) ? NULL : d_chart_frame_numbers(_out,
                                                   column->name,
                                                   column->type,
                                                   _count);

        if ( ( (!codes) &&
               (!numbers) ) ||
             (!d_chart_frame_label(_out,
                                   column->name,
                                   column->label)) )
        {
            return d_chart_frame_undo(_out);
        }

        for (uint32_t row = 0u; row < _count; ++row)
        {
            const uint32_t which = (_rows) ? _rows[row] : row;

            if (named)
            {
                codes[row] = column->codes[which];
            }
            else
            {
                numbers[row] = column->numbers[which];
            }
        }
    }

    _out->rows = _count;

    return true;
}
