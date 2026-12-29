/*******************************************************************************
* djinterp [render]                                        scene2d_cells_words.c
*
*   Lines of text that find their places, and then are written
* (scene2d_cells_words.h).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/render/c/scene2d_cells_words.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.27
*******************************************************************************/
#include "./scene2d_cells_words.h"  // corresponding header
// std
#include <limits.h>  // LONG_MAX
#include <math.h>    // ceil, fabs, floor, fmax, fmin
#include <stddef.h>  // size_t, NULL
// djinterp
#include "../../../../../inc/djinterp/c/util/color/color_mix.h"  // d_color_rgba_u8_equal
#include "../../../../../inc/djinterp/modules/render/c/text2d.h"  // d_text2d_width
#include "./cells2d_glyphs.h"  // d_cells2d_internal_text_next
#include "./render_room.h"  // d_render_internal_room


//==============================================================================
// 1.  THE PAINTER
//==============================================================================

/*
d_scene2d_cells_internal_over
  A channel at a time, as light is not: as a terminal does.
*/
struct dj_color_rgba_u8
d_scene2d_cells_internal_over(
    struct dj_color_rgba_u8 _under,
    struct dj_color_rgba_u8 _over,
    double                  _opacity
)
{
    const double            clear = _opacity * ((double)_over.a / 255.0);
    const double            part  = fmin(1.0,
                                         fmax(0.0,
                                              clear));
    struct dj_color_rgba_u8 color;  // filled before it is read

    color.r =
        (uint8_t)(((double)_under.r * (1.0 - part)) + ((double)_over.r * part) +
                  0.5);
    color.g =
        (uint8_t)(((double)_under.g * (1.0 - part)) + ((double)_over.g * part) +
                  0.5);
    color.b =
        (uint8_t)(((double)_under.b * (1.0 - part)) + ((double)_over.b * part) +
                  0.5);
    color.a = 255u;

    return color;
}


//==============================================================================
// 2.  WORDS
//==============================================================================

// SAME_LINE, PUSH_MOST, NAME_LEAST
//   constants: how far apart, in cells, words may stand and be on one line; how
// many cells words are moved along at most; and how many a name keeps where the
// number after it needs them.
#define SAME_LINE  0.1
#define PUSH_MOST  6
#define NAME_LEAST 4

/**
 * @brief How far down a line of text is: in the middle of the low box it is in,
 *        if it is near that.
 *
 * @param[in] _t   the painter.
 * @param[in] _at  where its middle is, in cells.
 * @return it, in cells.
 */
static
double
d_internal_cells_row(
    const struct dj_scene2d_cells_painter* _t,
    struct dj_point2d                      _at
)
{
    const uint32_t count =
        (_t->low_count < D_SCENE2D_CELLS_INTERNAL_LOW)
        ? _t->low_count
        : D_SCENE2D_CELLS_INTERNAL_LOW;

    for (uint32_t back = 1u; back <= count; ++back)
    {
        const struct dj_rect2d* box    =
            &_t->low[(_t->low_count - back) % D_SCENE2D_CELLS_INTERNAL_LOW];
        const double            middle = (box->y0 + box->y1) / 2.0;

        if ( (_at.x >= (box->x0 - 0.5))  &&
             (_at.x <= (box->x1 + 0.5))  &&
             (fabs(_at.y - middle) < 0.35) )
        {
            return middle;
        }
    }

    return _at.y;
}

/*
d_scene2d_cells_internal_keep
  In the painter's row of them, with the cells it would have for itself.
*/
void
d_scene2d_cells_internal_keep(
    struct dj_scene2d_cells_painter* _t,
    uint32_t                         _item,
    const struct dj_affine2d*        _by
)
{
    const struct dj_scene2d_item* item    = &_t->scene->items[_item];
    const char*                   text    = d_scene2d_text_of(_t->scene,
                                                              item);
    const double                  wide    = d_text2d_width(text,
                                                           item->count,
                                                           item->em,
                                                           item->weight);
    const struct dj_point2d       at      = d_affine2d_apply(
                                                _by,
                                                item->x,
                                                item->y - (item->em * 0.35));
    const double                  across  = fabs(_by->a);
    const bool                    upright =
        ((fabs(_by->b) * _t->options->aspect) > (across * 3.0));

    if ( (item->count == 0u) ||
         (!d_render_internal_room((void**)&_t->words,
                                  &_t->word_room,
                                  (size_t)_t->word_count + 1u,
                                  sizeof(struct dj_scene2d_cells_words))) )
    {
        _t->lost = ( (_t->lost) ||
                     (item->count > 0u) );

        return;
    }

    struct dj_scene2d_cells_words* words = &_t->words[_t->word_count];

    words->item    = _item;
    words->x       = at.x;
    words->y       = d_internal_cells_row(_t,
                                          at);
    words->needed  = d_cells2d_internal_text_cells(text,
                                                   item->count);
    words->span    = (upright) ? (wide * fabs(_by->b)) : (wide * fmax(
        across,
        fabs(_by->b)));
    words->row     = d_cells2d_internal_cell(words->y);
    words->upright = upright;
    words->held    =
        (_t->held_count > 0u) ? _t->held[_t->held_count - 1u] : d_rect2d_make(
            0.0,
            0.0,
            (double)_t->cells->columns,
            (double)_t->cells->rows);

    const double from =
        (item->anchor == D_SCENE2D_ANCHOR_START)
        ? at.x
        : (item->anchor == D_SCENE2D_ANCHOR_MIDDLE)
        ? (at.x - (words->span / 2.0))
        : (at.x - words->span);

    const long after = d_cells2d_internal_cell(from + words->span + 0.5);

    words->first    = d_cells2d_internal_cell(from + 0.5);
    words->last     = (after > words->first) ? (after - 1) : words->first;
    _t->word_count += 1u;

    return;
}

/**
 * @brief Whether words may be written on a cell: nothing drawn after them is
 *        over it, and it is on the paper they are on.
 *
 * @param[in] _t       the painter.
 * @param[in] _words   the words.
 * @param[in] _column  which column.
 * @param[in] _row     which row.
 * @param[in] _paper   the paper; NULL for any.
 * @return true if so.
 */
static
bool
d_internal_cells_word_may(
    const struct dj_scene2d_cells_painter* _t,
    const struct dj_scene2d_cells_words*   _words,
    long                                   _column,
    long                                   _row,
    const struct dj_color_rgba_u8*         _paper
)
{
    const double x = (double)_column + 0.5;
    const double y = (double)_row + 0.5;

    if ( (_column < 0)                          ||
         (_row < 0)                             ||
         (_column >= (long)_t->cells->columns)  ||
         (_row >= (long)_t->cells->rows)        ||
         (x < (_words->held.x0 - 0.5))          ||
         (x > (_words->held.x1 + 0.5))          ||
         (y < (_words->held.y0 - 0.5))          ||
         (y > (_words->held.y1 + 0.5)) )
    {
        return false;
    }

    const struct dj_scene2d_cells_under* under = d_scene2d_cells_internal_under(
                                                     _t,
                                                     d_cells2d_at(
                                                         _t->cells,
                                                         (uint32_t)_column,
                                                         (uint32_t)_row));

    return ( (under->covered <= _words->item) &&
             ( (!_paper) ||
               (d_color_rgba_u8_equal(under->paper,
                                      *_paper)) ) );
}

/**
 * @brief Whether a cell has a small shape in it, which no word goes over.
 *
 * @param[in] _cell  the cell.
 * @return true if so.
 */
static
bool
d_internal_cells_cell_small(
    const struct dj_cells2d_cell* _cell
)
{
    return ( ( (_cell->code >= 0x25A0u) &&
               (_cell->code <= 0x25FFu) ) ||
             (_cell->code == 0x2713u) );
}

/**
 * @brief Finds how far words may go past the room the scene has for them, to
 *        one side: to the words that are there, or to where the paper is
 *        another.
 *
 * @param[in] _t       the painter.
 * @param[in] _at      which words.
 * @param[in] _from    their last cell on that side.
 * @param[in] _way     1 for the far side, -1 for the near one.
 * @param[in] _wanted  how many are wanted.
 * @return how many cells.
 */
static
long
d_internal_cells_word_reach(
    const struct dj_scene2d_cells_painter* _t,
    uint32_t                               _at,
    long                                   _from,
    long                                   _way,
    long                                   _wanted
)
{
    const struct dj_scene2d_cells_words* words = &_t->words[_at];
    const long                           start =
        (words->first >= 0) ? words->first : 0;
    struct dj_color_rgba_u8              paper = _t->cells->paper;
    long                                 most  = _wanted;

    if (d_internal_cells_word_may(_t,
                                  words,
                                  start,
                                  words->row,
                                  NULL))
    {
        const struct dj_cells2d_cell* first =
            d_cells2d_at(_t->cells,
                         (uint32_t)start,
                         (uint32_t)words->row);

        paper = d_scene2d_cells_internal_under(_t,
                                               first)->paper;
    }

    for (uint32_t each = 0u; each < _t->word_count; ++each)
    {
        const struct dj_scene2d_cells_words* other = &_t->words[each];
        const bool                           named =
            ( (_t->scene->items[words->item].anchor == D_SCENE2D_ANCHOR_END) &&
              (_t->scene->items[other->item].anchor ==
               D_SCENE2D_ANCHOR_START) );
        const long                           least =
            (other->first + NAME_LEAST) - 1;
        const long                           last  =
            ( (named) &&
              (least < other->last) ) ? least : other->last;
        const long                           gap   =
            (_way > 0) ? (other->first - _from) : (_from - last);

        // a cell between them, for two words not to be one
        if ( (each != _at)               &&
             (!other->upright)           &&
             (other->row == words->row)  &&
             (gap >= 0) )
        {
            most = ((gap - 2) < most) ? (gap - 2) : most;
        }
    }

    most = (most < 0) ? 0 : most;

    for (long step = 1; step <= most; ++step)
    {
        // a letter or two may go over an edge, for a word to be whole
        if ( (!d_internal_cells_word_may(_t,
                                         words,
                                         _from + (_way * step),
                                         words->row,
                                         (step > 2) ? &paper : NULL)) ||
             (d_internal_cells_cell_small(d_cells2d_at(
                                              _t->cells,
                                              (uint32_t)(_from + (_way * step)),
                                              (uint32_t)words->row))) )
        {
            return step - 1;
        }
    }

    return most;
}

/**
 * @brief The cells that words take where all of them are written.
 *
 * @param[in]  _t     the painter.
 * @param[in]  _at    which words.
 * @param[out] _from  receives the first.
 * @param[out] _to    receives the last.
 */
static
void
d_internal_cells_words_cells(
    const struct dj_scene2d_cells_painter* _t,
    uint32_t                               _at,
    long*                                  _from,
    long*                                  _to
)
{
    const struct dj_scene2d_cells_words* words  = &_t->words[_at];
    const enum dj_scene2d_anchor         anchor =
        _t->scene->items[words->item].anchor;

    *_from =
        (anchor == D_SCENE2D_ANCHOR_START)
        ? words->first
        : (anchor == D_SCENE2D_ANCHOR_END)
        ? ((words->last - words->needed) + 1)
        : d_cells2d_internal_cell(
              (words->x - ((double)words->needed / 2.0)) + 0.5);
    *_to   = (*_from + words->needed) - 1;

    return;
}

/**
 * @brief Whether other words are in a row of cells, or right beside it.
 *
 * @param[in] _t     the painter.
 * @param[in] _at    which words are asked about.
 * @param[in] _row   the row.
 * @param[in] _from  its first cell.
 * @param[in] _to    its last.
 * @return true if so; those on the line of the words that are asked about do
 *         not count.
 */
static
bool
d_internal_cells_words_near(
    const struct dj_scene2d_cells_painter* _t,
    uint32_t                               _at,
    long                                   _row,
    long                                   _from,
    long                                   _to
)
{
    const double line = _t->words[_at].y;

    for (uint32_t each = 0u; each < _t->word_count; ++each)
    {
        const struct dj_scene2d_cells_words* other = &_t->words[each];
        long                                 from  = 0;
        long                                 to    = 0;

        d_internal_cells_words_cells(_t,
                                     each,
                                     &from,
                                     &to);

        if ( (fabs(other->y - line) > SAME_LINE)  &&
             (!other->upright)                    &&
             (other->row == _row)                 &&
             (from <= (_to + 1))                  &&
             (to >= (_from - 1)) )
        {
            return true;
        }
    }

    return false;
}

/**
 * @brief Moves a line of words to the next row, or to the one before: all that
 *        stand on it, or none.
 *
 * @param[in,out] _t    the painter.
 * @param[in]     _at   one of the words.
 * @param[in]     _way  1 for the next, -1 for the one before.
 * @return true, or false where there is no room for one of them.
 */
static
bool
d_internal_cells_words_move(
    struct dj_scene2d_cells_painter* _t,
    uint32_t                         _at,
    long                             _way
)
{
    const double line = _t->words[_at].y;
    const long   row  = _t->words[_at].row;

    for (uint32_t each = 0u; each < _t->word_count; ++each)
    {
        const struct dj_scene2d_cells_words* words = &_t->words[each];
        long                                 from  = 0;
        long                                 to    = 0;

        if ( (words->upright)     ||
             (words->row != row)  ||
             (fabs(words->y - line) > SAME_LINE) )
        {
            continue;
        }

        d_internal_cells_words_cells(_t,
                                     each,
                                     &from,
                                     &to);
        from = (from < 0) ? 0 : from;
        to   =
            (to < (long)_t->cells->columns)
            ? to
            : ((long)_t->cells->columns - 1);

        if (d_internal_cells_words_near(_t,
                                        each,
                                        row + _way,
                                        from,
                                        to))
        {
            return false;
        }

        for (long column = from; column <= to; ++column)
        {
            if (!d_internal_cells_word_may(_t,
                                           words,
                                           column,
                                           row,
                                           NULL))
            {
                return false;
            }

            // on the paper they are on, with nothing drawn there
            const struct dj_cells2d_cell*  cell  = d_cells2d_at(
                                                       _t->cells,
                                                       (uint32_t)column,
                                                       (uint32_t)row);
            const struct dj_color_rgba_u8* paper =
                &d_scene2d_cells_internal_under(_t,
                                                cell)->paper;

            if ( (!d_internal_cells_word_may(_t,
                                             words,
                                             column,
                                             row + _way,
                                             paper)) ||
                 (d_cells2d_at(_t->cells,
                               (uint32_t)column,
                               (uint32_t)(row + _way))->code != 0u) )
            {
                return false;
            }
        }
    }

    for (uint32_t each = 0u; each < _t->word_count; ++each)
    {
        struct dj_scene2d_cells_words* words = &_t->words[each];

        words->row += ( (!words->upright)    &&
                        (words->row == row)  &&
                        (fabs(words->y - line) <= SAME_LINE) ) ? _way : 0;
    }

    return true;
}

/**
 * @brief Moves the words after others along, for those to be whole, where
 *        nothing is between them and there is room after.
 *
 * @param[in,out] _t   the painter.
 * @param[in]     _at  which words are to be whole.
 */
static
void
d_internal_cells_words_push(
    struct dj_scene2d_cells_painter* _t,
    uint32_t                         _at
)
{
    const struct dj_scene2d_cells_words* words = &_t->words[_at];
    struct dj_scene2d_cells_words*       next  = NULL;

    for (uint32_t each = 0u; each < _t->word_count; ++each)
    {
        struct dj_scene2d_cells_words* other = &_t->words[each];

        next = ( (!other->upright)              &&
                 (other->row == words->row)     &&
                 (other->first > words->first)  &&
                 ( (!next) ||
                   (other->first < next->first) ) ) ? other : next;
    }

    const long by =
        (next) ? ((words->first + words->needed + 1) - next->first) : 0;

    if ( (by <= 0)                                                         ||
         (by > PUSH_MOST)                                                  ||
         (words->upright)                                                  ||
         (_t->scene->items[words->item].anchor != D_SCENE2D_ANCHOR_START)  ||
         (_t->scene->items[next->item].anchor != D_SCENE2D_ANCHOR_START) )
    {
        return;
    }

    const long end = next->first + by + next->needed;

    for (uint32_t each = 0u; each < _t->word_count; ++each)
    {
        const struct dj_scene2d_cells_words* other = &_t->words[each];

        if ( (other != next)               &&
             (other->row == next->row)     &&
             (other->first > next->first)  &&
             (other->first <= end) )
        {
            return;
        }
    }

    for (long column = words->last + 1; column < end; ++column)
    {
        if ( (!d_internal_cells_word_may(_t,
                                         words,
                                         column,
                                         words->row,
                                         NULL)) ||
             (d_cells2d_at(_t->cells,
                           (uint32_t)column,
                           (uint32_t)words->row)->code != 0u) )
        {
            return;
        }
    }

    next->first += by;
    next->last  += by;
    next->x     += (double)by;

    return;
}

/**
 * @brief Finds places for words that are in each other's way, where cells are
 *        larger than what is between them.
 *
 * @param[in,out] _t  the painter.
 */
static
void
d_internal_cells_words_settle(
    struct dj_scene2d_cells_painter* _t
)
{
    for (uint32_t at = 0u; at < _t->word_count; ++at)
    {
        long from = 0;
        long to   = 0;

        if (_t->words[at].upright)
        {
            continue;
        }

        d_internal_cells_words_cells(_t,
                                     at,
                                     &from,
                                     &to);

        for (uint32_t each = at + 1u; each < _t->word_count; ++each)
        {
            const struct dj_scene2d_cells_words* other = &_t->words[each];
            const double                         below =
                other->y - _t->words[at].y;
            long                                 first = 0;
            long                                 last  = 0;

            d_internal_cells_words_cells(_t,
                                         each,
                                         &first,
                                         &last);

            // of two lines in one row, the lower goes down, or the upper up
            if ( (!other->upright)                  &&
                 (other->row == _t->words[at].row)  &&
                 (fabs(below) > SAME_LINE)          &&
                 (first <= (to + 1))                &&
                 (last >= (from - 1)) )
            {
                if (!d_internal_cells_words_move(_t,
                                                 (below > 0.0) ? each : at,
                                                 1))
                {
                    (void)d_internal_cells_words_move(_t,
                                                      (below > 0.0) ? at : each,
                                                      -1);
                }
            }
        }
    }

    for (uint32_t at = 0u; at < _t->word_count; ++at)
    {
        d_internal_cells_words_push(_t,
                                    at);
    }

    return;
}

/**
 * @brief Writes a character in a cell.
 *
 * @param[in,out] _t       the painter.
 * @param[in]     _words   the words it is of.
 * @param[in]     _column  which column.
 * @param[in]     _row     which row.
 * @param[in]     _code    the character.
 */
static
void
d_internal_cells_word_put(
    struct dj_scene2d_cells_painter*     _t,
    const struct dj_scene2d_cells_words* _words,
    long                                 _column,
    long                                 _row,
    uint32_t                             _code
)
{
    const struct dj_scene2d_item* item = &_t->scene->items[_words->item];

    if (!d_internal_cells_word_may(_t,
                                   _words,
                                   _column,
                                   _row,
                                   NULL))
    {
        return;
    }

    struct dj_cells2d_cell*       cell  = d_cells2d_at(_t->cells,
                                                       (uint32_t)_column,
                                                       (uint32_t)_row);
    const struct dj_color_rgba_u8 paper =
        d_scene2d_cells_internal_under(_t,
                                       cell)->paper;
    const bool                    wide  =
        ( (d_cells2d_internal_code_width(_code) == 2u) &&
          ((_column + 1) < (long)_t->cells->columns) );

    cell->code   = ( (_t->options->ascii) &&
                     (_code > 0x7Eu) ) ? (uint32_t)'?' : _code;
    cell->paper  = paper;
    cell->ink    = d_scene2d_cells_internal_over(paper,
                                                 item->fill.color,
                                                 item->opacity);
    cell->flags &= (uint32_t)D_CELLS2D_PAINTED;
    cell->flags |= (item->weight >= 600) ? (uint32_t)D_CELLS2D_BOLD : 0u;
    cell->flags |= (wide) ? (uint32_t)D_CELLS2D_WIDE : 0u;

    if (!d_color_rgba_u8_equal(paper,
                               _t->cells->paper))
    {
        cell->flags |= (uint32_t)D_CELLS2D_PAINTED;
    }

    if (wide)
    {
        cell[1]       = cell[0];
        cell[1].code  = 0u;
        cell[1].flags =
            (cell[0].flags & ~(uint32_t)D_CELLS2D_WIDE) |
            (uint32_t)D_CELLS2D_AFTER;
    }

    return;
}

/**
 * @brief Writes words whose letters stand on one another, the last where the
 *        first would be if they were turned.
 *
 * @param[in,out] _t      the painter.
 * @param[in]     _words  the words.
 */
static
void
d_internal_cells_words_upright(
    struct dj_scene2d_cells_painter*     _t,
    const struct dj_scene2d_cells_words* _words
)
{
    const struct dj_scene2d_item* item   = &_t->scene->items[_words->item];
    const char*                   text   = d_scene2d_text_of(_t->scene,
                                                             item);
    const long                    needed = _words->needed;
    const long                    room   =
        d_cells2d_internal_cell(fmax(1.0,
                                     ceil(_words->span)));
    const long                    shown  =
        (needed < (room + 1)) ? needed : (room + 1);
    long                          row    = (_words->row - shown) + 1;
    uint32_t                      code   = 0u;

    for (size_t at = 0u; ( (at < item->count) &&
                           (row <= _words->row) ); ++row)
    {
        at += d_cells2d_internal_text_next(text + at,
                                           item->count - at,
                                           &code);
        d_internal_cells_word_put(_t,
                                  _words,
                                  d_cells2d_internal_cell(_words->x),
                                  row,
                                  code);
    }

    return;
}

/**
 * @brief How many cells words have before the next on their row, and one that
 *        is empty.
 *
 * @param[in] _t   the painter.
 * @param[in] _at  which words.
 * @return how many; as many as there may be where none is after them.
 */
static
long
d_internal_cells_words_clear(
    const struct dj_scene2d_cells_painter* _t,
    uint32_t                               _at
)
{
    const struct dj_scene2d_cells_words* words = &_t->words[_at];
    long                                 clear = LONG_MAX;

    for (uint32_t each = 0u; each < _t->word_count; ++each)
    {
        const struct dj_scene2d_cells_words* other = &_t->words[each];
        const long                           cells =
            (other->first - words->first) - 1;

        clear = ( (!other->upright)           &&
                  (other->row == words->row)  &&
                  (cells >= 0)                &&
                  (cells < clear) ) ? cells : clear;
    }

    return clear;
}

/**
 * @brief Writes some words between what else there is.
 *
 * @param[in,out] _t   the painter.
 * @param[in]     _at  which words.
 */
static
void
d_internal_cells_words_write(
    struct dj_scene2d_cells_painter* _t,
    uint32_t                         _at
)
{
    struct dj_scene2d_cells_words* words  = &_t->words[_at];
    const struct dj_scene2d_item*  item   = &_t->scene->items[words->item];
    const char*                    text   = d_scene2d_text_of(_t->scene,
                                                              item);
    const long                     needed = words->needed;
    const long                     given  = (words->last - words->first) + 1;
    const long                     more   = needed - given;
    long                           first  = words->first;
    long                           room   = given;

    if (words->upright)
    {
        d_internal_cells_words_upright(_t,
                                       words);

        return;
    }

    if (item->anchor == D_SCENE2D_ANCHOR_START)
    {
        const long clear = d_internal_cells_words_clear(_t,
                                                        _at);

        room += (more > 0) ? d_internal_cells_word_reach(_t,
                                                         _at,
                                                         words->last,
                                                         1,
                                                         more) : 0;
        room  = (clear < room) ? clear : room;
    }
    else if (item->anchor == D_SCENE2D_ANCHOR_END)
    {
        room        += (more > 0) ? d_internal_cells_word_reach(_t,
                                                                _at,
                                                                words->first,
                                                                -1,
                                                                more) : 0;
        first        = (words->last - ((needed < room) ? needed : room)) + 1;
        words->first = first;
    }
    else
    {
        const long half = (more > 0) ? ((more + 1) / 2) : 0;
        const long near = (half > 0) ? d_internal_cells_word_reach(_t,
                                                                   _at,
                                                                   words->first,
                                                                   -1,
                                                                   half) : 0;
        const long far  = (half > 0) ? d_internal_cells_word_reach(_t,
                                                                   _at,
                                                                   words->last,
                                                                   1,
                                                                   half) : 0;
        const long both = (near < far) ? near : far;

        room += both * 2;
        first =
            d_cells2d_internal_cell(words->x - ((double)((needed < room)
                                                         ? needed
                                                         : room) / 2.0) + 0.5);
    }

    const bool cut    = (needed > room);
    long       column = first;
    uint32_t   code   = 0u;

    for (size_t at = 0u; ( (at < item->count) &&
                           (column < (first + room - ((cut) ? 1 : 0))) ); )
    {
        at += d_cells2d_internal_text_next(text + at,
                                           item->count - at,
                                           &code);

        if (code != 0u)
        {
            d_internal_cells_word_put(_t,
                                      words,
                                      column,
                                      words->row,
                                      code);
            column += (long)d_cells2d_internal_code_width(code);
        }
    }

    if ( (cut) &&
         (room > 1) )
    {
        d_internal_cells_word_put(
            _t,
            words,
            column,
            words->row,
            (_t->options->ascii) ? (uint32_t)'.' : 0x2026u);
    }

    return;
}

/*
d_scene2d_cells_internal_words
  Each is settled in a place, and then written between what else there is.
*/
void
d_scene2d_cells_internal_words(
    struct dj_scene2d_cells_painter* _t
)
{
    d_internal_cells_words_settle(_t);

    // what ends at its place first, numbers mostly: names have what these leave
    for (uint32_t turn = 0u; turn < 2u; ++turn)
    {
        for (uint32_t at = 0u; at < _t->word_count; ++at)
        {
            if ((_t->scene->items[_t->words[at].item].anchor ==
                 D_SCENE2D_ANCHOR_END) == (turn == 0u))
            {
                d_internal_cells_words_write(_t,
                                             at);
            }
        }
    }

    return;
}
