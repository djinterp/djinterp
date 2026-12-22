/*******************************************************************************
* djinterp [text]                                                text_distance.c
*
*   The optimal string alignment distance over a band: d[i][j] is kept only
* where |i - j| is within the reach, the smaller of the limit and the longer
* length, row i at cells[i % 3] with d[i][j] at column j - i + reach. Each
* neighbour of a cell inside the band lies inside it, or in the table's first
* column, set apart, so no cell reads one outside the table. The rows stop as
* soon as one holds nothing within the reach.
*   Texts without their underscores, where the flag asks, are copied first,
* and the distance taken between the copies.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/text/text_distance.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.19
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../inc/djinterp/c/text/text_distance.h"  // corresponding header

// std
#include <stdlib.h>  // malloc, free


//==============================================================================
// FILE-LOCAL DEFINITIONS
//==============================================================================

// D_INTERNAL_DISTANCE_STACK_REACH
//   constant: the greatest reach whose band is kept on the stack.
#define D_INTERNAL_DISTANCE_STACK_REACH  64u

// D_INTERNAL_DISTANCE_STACK_TEXT
//   constant: the longest text copied without its underscores on the stack.
#define D_INTERNAL_DISTANCE_STACK_TEXT   128u

// dj_internal_distance_band
//   struct: the band, and how the texts are compared.
struct dj_internal_distance_band
{
    const char* a;
    size_t      a_length;
    const char* b;
    size_t      b_length;
    unsigned    flags;
    size_t      reach;
    size_t      width;
    size_t*     cells;
};

/**
 * @brief The smaller of two counts.
 *
 * @param[in] _a  one count.
 * @param[in] _b  the other.
 * @return the smaller.
 */
static size_t
d_internal_distance_least(
    size_t _a,
    size_t _b
)
{
    return (_a < _b) ? _a : _b;
}

/**
 * @brief Whether two bytes count as the same, as the flags compare them.
 *
 * @param[in] _flags  the flags.
 * @param[in] _x      one byte.
 * @param[in] _y      the other.
 * @return true when they match.
 */
static bool
d_internal_distance_same(
    unsigned _flags,
    char     _x,
    char     _y
)
{
    // ASCII letters folded to lower case where asked
    if ((_flags & D_TEXT_DISTANCE_FOLD_CASE) != 0u)
    {
        _x = ( (_x >= 'A') &&
               (_x <= 'Z') ) ? (char)(_x - 'A' + 'a') : _x;
        _y = ( (_y >= 'A') &&
               (_y <= 'Z') ) ? (char)(_y - 'A' + 'a') : _y;
    }

    return (_x == _y);
}

/**
 * @brief The cell of row `_row`, column `_column`, of the band.
 *
 * @param[in] _band    the band.
 * @param[in] _row     the row, i.
 * @param[in] _column  the column, j - i + reach.
 * @return a pointer to the cell.
 */
static size_t*
d_internal_distance_at(
    const struct dj_internal_distance_band* _band,
    size_t                                  _row,
    size_t                                  _column
)
{
    return _band->cells + ((_row % 3u) * _band->width) + _column;
}

/**
 * @brief Computes one cell of the band inside the table.
 *
 * @param[in] _band  the band.
 * @param[in] _i     the row; at least 1.
 * @param[in] _t     the column of the band; j = i + t - reach, at least 1.
 * @return d[i][j], at most the reach plus one.
 */
static size_t
d_internal_distance_cell(
    const struct dj_internal_distance_band* _band,
    size_t                                  _i,
    size_t                                  _t
)
{
    const size_t reach = _band->reach;
    const size_t j     = _i + _t - reach;
    const char   x     = _band->a[_i - 1u];
    const char   y     = _band->b[j - 1u];
    size_t       best  = *d_internal_distance_at(_band,
                                                 _i - 1u,
                                                 _t) +
                         ((d_internal_distance_same(_band->flags,
                                                    x,
                                                    y)) ? 0u : 1u);

    // a deletion, from the cell above
    if (_t < (2u * reach))
    {
        best = d_internal_distance_least(best,
                                         *d_internal_distance_at(_band,
                                                                 _i - 1u,
                                                                 _t + 1u) +
                                         1u);
    }

    // an insertion, from the cell before
    if (_t > 0u)
    {
        best = d_internal_distance_least(best,
                                         *d_internal_distance_at(_band,
                                                                 _i,
                                                                 _t - 1u) +
                                         1u);
    }

    // two neighbours swapped, where a swap counts one
    if ( ((_band->flags & D_TEXT_DISTANCE_NO_SWAP) == 0u)  &&
         (_i > 1u)                                         &&
         (j > 1u)                                          &&
         (d_internal_distance_same(_band->flags,
                                   x,
                                   _band->b[j - 2u]))      &&
         (d_internal_distance_same(_band->flags,
                                   _band->a[_i - 2u],
                                   y)) )
    {
        best = d_internal_distance_least(best,
                                         *d_internal_distance_at(_band,
                                                                 _i - 2u,
                                                                 _t) +
                                         1u);
    }

    return d_internal_distance_least(best,
                                     reach + 1u);
}

/**
 * @brief Fills one row of the band.
 *
 * @param[in,out] _band  the band.
 * @param[in]     _i     the row; at least 1.
 * @return the row's least cell, which ends the search once past the reach.
 */
static size_t
d_internal_distance_row(
    struct dj_internal_distance_band* _band,
    size_t                            _i
)
{
    const size_t reach = _band->reach;
    size_t       least = reach + 1u;

    // each column of the band
    for (size_t t = 0u; t <= (2u * reach); ++t)
    {
        size_t* const cell = d_internal_distance_at(_band,
                                                    _i,
                                                    t);

        // before the table, past it, its first column, or within
        if ( ((_i + t) < reach) ||
             ((_i + t - reach) > _band->b_length) )
        {
            *cell = reach + 1u;
        }
        else if ((_i + t) == reach)
        {
            *cell = _i;
        }
        else
        {
            *cell = d_internal_distance_cell(_band,
                                             _i,
                                             t);
        }

        least = d_internal_distance_least(least,
                                          *cell);
    }

    return least;
}

/**
 * @brief The distance between two texts as they stand, over the band.
 *
 * @param[in,out] _band  the band, its texts, flags and reach set.
 * @return the distance, or the reach plus one past it;
 *         D_TEXT_DISTANCE_FAILED where storage could not be had.
 */
static size_t
d_internal_distance_measure(
    struct dj_internal_distance_band* _band
)
{
    size_t stack[3u * ((2u * D_INTERNAL_DISTANCE_STACK_REACH) + 1u)];

    _band->width = (2u * _band->reach) + 1u;
    _band->cells = (_band->reach <= D_INTERNAL_DISTANCE_STACK_REACH)
                   ? stack
                   : (size_t*)malloc(3u * _band->width * sizeof(size_t));

    // no room for the band
    if (!_band->cells)
    {
        return D_TEXT_DISTANCE_FAILED;
    }

    // row 0, d[0][j] = j, as far as the second text or the band reaches
    for (size_t j = 0u;
         ( (j <= _band->b_length) &&
           (j <= _band->reach) );
         ++j)
    {
        *d_internal_distance_at(_band,
                                0u,
                                _band->reach + j) = j;
    }

    size_t least = 0u;

    // each later row, until one has nothing within the reach
    for (size_t i = 1u;
         ( (least <= _band->reach) &&
           (i <= _band->a_length) );
         ++i)
    {
        least = d_internal_distance_row(_band,
                                        i);
    }

    const size_t distance =
        (least > _band->reach)
        ? (_band->reach + 1u)
        : *d_internal_distance_at(_band,
                                  _band->a_length,
                                  _band->b_length + _band->reach -
                                  _band->a_length);

    // a band on the heap goes back
    if (_band->cells != stack)
    {
        free(_band->cells);
    }

    return distance;
}

/**
 * @brief Copies a text without its underscores.
 *
 * @param[in]  _text    the text.
 * @param[in]  _length  its length.
 * @param[in]  _stack   room for D_INTERNAL_DISTANCE_STACK_TEXT bytes.
 * @param[out] _out     receives the copy: `_stack`, or storage on the heap.
 * @return the copy's length; D_TEXT_DISTANCE_FAILED where storage could not
 *         be had.
 */
static size_t
d_internal_distance_strip(
    const char* _text,
    size_t      _length,
    char*       _stack,
    char**      _out
)
{
    *_out = (_length <= D_INTERNAL_DISTANCE_STACK_TEXT)
            ? _stack
            : (char*)malloc(_length);

    // no room for the copy
    if ( (!*_out) &&
         (_length > 0u) )
    {
        return D_TEXT_DISTANCE_FAILED;
    }

    size_t kept = 0u;

    // each byte, in order
    for (size_t at = 0u; at < _length; ++at)
    {
        // an underscore is left out
        if (_text[at] != '_')
        {
            (*_out)[kept++] = _text[at];
        }
    }

    return kept;
}


//==============================================================================
// 2.  THE DISTANCE
//==============================================================================

/*
d_text_distance
  Underscores left out first where asked; then lengths further apart than the
reach stop at once, and the band measures the rest.
*/
size_t
d_text_distance(
    const char* _a,
    size_t      _a_length,
    const char* _b,
    size_t      _b_length,
    unsigned    _flags,
    size_t      _limit
)
{
    char  a_stack[D_INTERNAL_DISTANCE_STACK_TEXT];  // filled before it is read
    char  b_stack[D_INTERNAL_DISTANCE_STACK_TEXT];  // filled before it is read
    char* a_copy = NULL;
    char* b_copy = NULL;

    // a text missing for a length is taken as empty
    if (!_a)
    {
        _a_length = 0u;
    }

    // likewise the other
    if (!_b)
    {
        _b_length = 0u;
    }

    struct dj_internal_distance_band band =
    {
        _a, _a_length, _b, _b_length, _flags, 0u, 0u, NULL
    };

    // underscores left out of both, where asked
    if ((_flags & D_TEXT_DISTANCE_IGNORE_UNDERSCORE) != 0u)
    {
        band.a_length = d_internal_distance_strip(_a,
                                                  _a_length,
                                                  a_stack,
                                                  &a_copy);
        band.b_length = d_internal_distance_strip(_b,
                                                  _b_length,
                                                  b_stack,
                                                  &b_copy);
        band.a        = a_copy;
        band.b        = b_copy;
    }

    const size_t longer   = (band.a_length > band.b_length)
                            ? band.a_length
                            : band.b_length;
    size_t       distance = D_TEXT_DISTANCE_FAILED;

    // a copy that could not be had fails the measure
    if ( (band.a_length != D_TEXT_DISTANCE_FAILED) &&
         (band.b_length != D_TEXT_DISTANCE_FAILED) )
    {
        band.reach = d_internal_distance_least(_limit,
                                               longer);
        distance   = ( (band.a_length > (band.b_length + band.reach)) ||
                       (band.b_length > (band.a_length + band.reach)) )
                     ? (band.reach + 1u)
                     : d_internal_distance_measure(&band);
    }

    // copies on the heap go back
    if ( (a_copy != NULL) &&
         (a_copy != a_stack) )
    {
        free(a_copy);
    }

    // likewise the other
    if ( (b_copy != NULL) &&
         (b_copy != b_stack) )
    {
        free(b_copy);
    }

    return distance;
}
