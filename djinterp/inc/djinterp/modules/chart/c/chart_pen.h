/*******************************************************************************
* djinterp [chart]                                                   chart_pen.h
*
* What a mark of a chart draws with. A chart says which column of its data each
* channel is by - where a thing is, how large, of what colour - and a mark asks
* a pen, row by row: which part of the way it is along x, from where to where a
* box of it goes, what it is painted with. The pen knows the scales and the
* space, and a mark neither.
*   A mark is a function and how it looks, as a value; those there are are in
* chart_mark.h, and a program's own is one that it fills in.
*
* HOW TO USE
* ----------
*     // a mark of a program's own: a flag on a pole at each row
*     static void draw_flags(const struct dj_chart_mark* mark,
*                            const struct dj_chart_pen* pen,
*                            const uint32_t* rows, uint32_t count)
*     {
*         for (uint32_t at = 0u; at < count; ++at)
*         {
*             struct dj_point2d place;
*
*             if (d_chart_pen_point(pen, rows[at], &place))
*             {
*                 d_chart_pen_done(mark, pen, rows[at],
*                                  d_scene2d_rect(pen->scene, place.x, place.y,
*                                                 9.0, 6.0, 0.0));
*             }
*         }
*     }
*
*     struct dj_chart_mark flags = d_chart_mark_of("flags", &draw_flags);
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
* path:      /inc/djinterp/modules/chart/c/chart_pen.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CHANNELS
    --------
    1.  What a mark is drawn by
         1.  dj_chart_channel
         2.  D_CHART_CHANNELS
         3.  dj_chart_scale_at
         4.  D_CHART_SCALES
         5.  d_chart_channel_scale
    2.  What one is bound to
         1.  dj_chart_bind_kind
         2.  dj_chart_bound
2.  MARKS
    -----
    1.  The type
         1.  dj_chart_draw_fn
         2.  dj_chart_ink
         3.  dj_chart_mark
         4.  d_chart_mark_of
3.  PENS
    ----
    1.  The type
         1.  dj_chart_pen
    2.  What is in a row
         1.  d_chart_pen_has
         2.  d_chart_pen_value
         3.  d_chart_pen_share
         4.  d_chart_pen_text
    3.  Where it is
         1.  dj_chart_lies
         2.  d_chart_pen_lies
         3.  d_chart_pen_out
         4.  d_chart_pen_stands
         5.  d_chart_pen_reach
         6.  d_chart_pen_part
         7.  d_chart_pen_place
         8.  d_chart_pen_point
    4.  What it looks like
         1.  d_chart_pen_paint
         2.  d_chart_pen_much
         3.  d_chart_scale_paint
         4.  d_chart_scale_drawn
         5.  d_chart_symbol
         6.  d_chart_pen_shape
    5.  Drawing
         1.  d_chart_pen_done
         2.  d_chart_pen_box
         3.  d_chart_pen_path
         4.  d_chart_pen_stroke
*/

#ifndef DJINTERP_C_CHART_PEN_H
#define DJINTERP_C_CHART_PEN_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // NULL, size_t
// djinterp
#include "../../../c/djinterp.h"                  // framework root
#include "../../../c/text/numeric/number_text.h"  // dj_number_text
#include "../../render/c/affine2d.h"              // dj_point2d
#include "../../render/c/captions2d.h"            // dj_key2d_mark
#include "../../render/c/labels2d.h"              // dj_labels2d
#include "../../render/c/look2d.h"                // dj_look2d
#include "../../render/c/path2d.h"                // dj_path2d
#include "../../render/c/path2d_shapes.h"         // dj_path2d_course
#include "../../render/c/scene2d.h"               // dj_scene2d
#include "./chart_frame.h"                        // dj_chart_frame
#include "./chart_scale.h"                        // dj_chart_scale
#include "./chart_space.h"                        // dj_chart_space
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  CHANNELS
//==============================================================================

// 1.1    What a mark is drawn by
//------------------------------------------------------------------------------
// 1.1.1
// dj_chart_channel
//   enum: what of a mark a column can say.
enum dj_chart_channel
{
    D_CHART_X       = 0,   // where it is, to the right
    D_CHART_X2      = 1,   // where it ends, for one that goes from x to here
    D_CHART_Y       = 2,   // up
    D_CHART_Y2      = 3,
    D_CHART_COLOR   = 4,   // one of some colours, for names; how dark, for
                           // numbers
    D_CHART_SIZE    = 5,   // how large
    D_CHART_SHAPE   = 6,   // which symbol
    D_CHART_OPACITY = 7,
    D_CHART_WIDTH   = 8,   // how wide its line is
    D_CHART_TEXT    = 9,   // what is written
    D_CHART_BESIDE  = 10,  // what stands side by side in the room of one name
    D_CHART_GROUP   = 11,  // what belongs together: a line for each
    D_CHART_ORDER   = 12,  // in what order a line goes through it
    D_CHART_OWN     = 13   // the first of four that are a program's
};

// 1.1.2
// D_CHART_CHANNELS
//   constant: how many there are, with those of a program.
#define D_CHART_CHANNELS 17u

// 1.1.3
// dj_chart_scale_at
//   enum: which scale each of them is on. The rest are on none.
enum dj_chart_scale_at
{
    D_CHART_SCALE_X       = 0,  // x and x2
    D_CHART_SCALE_Y       = 1,  // y and y2
    D_CHART_SCALE_COLOR   = 2,
    D_CHART_SCALE_SIZE    = 3,
    D_CHART_SCALE_SHAPE   = 4,
    D_CHART_SCALE_OPACITY = 5,
    D_CHART_SCALE_WIDTH   = 6,
    D_CHART_SCALE_BESIDE  = 7,
    D_CHART_SCALE_NONE    = 8
};

// 1.1.4
// D_CHART_SCALES
//   constant: how many scales a chart has.
#define D_CHART_SCALES 8u

// 1.1.5
/**
 * @brief Which scale a channel is on.
 *
 * @param[in] _channel  the channel.
 * @return it; D_CHART_SCALE_NONE for one that is on none.
 */
D_STATIC_INLINE
enum dj_chart_scale_at
d_chart_channel_scale(
    enum dj_chart_channel _channel
)
{
    switch (_channel)
    {
        case D_CHART_X:
        case D_CHART_X2:
            return D_CHART_SCALE_X;

        case D_CHART_Y:
        case D_CHART_Y2:
            return D_CHART_SCALE_Y;

        case D_CHART_COLOR:
            return D_CHART_SCALE_COLOR;

        case D_CHART_SIZE:
            return D_CHART_SCALE_SIZE;

        case D_CHART_SHAPE:
            return D_CHART_SCALE_SHAPE;

        case D_CHART_OPACITY:
            return D_CHART_SCALE_OPACITY;

        case D_CHART_WIDTH:
            return D_CHART_SCALE_WIDTH;

        case D_CHART_BESIDE:
            return D_CHART_SCALE_BESIDE;

        case D_CHART_TEXT:
        case D_CHART_GROUP:
        case D_CHART_ORDER:
        case D_CHART_OWN:
        default:
            return D_CHART_SCALE_NONE;
    }
}

// 1.2    What one is bound to
//------------------------------------------------------------------------------
// 1.2.1
// dj_chart_bind_kind
//   enum: what a channel is by.
enum dj_chart_bind_kind
{
    D_CHART_BIND_NONE   = 0,
    D_CHART_BIND_COLUMN = 1,  // a column: each row has its own
    D_CHART_BIND_NUMBER = 2,  // one number, the same in every row
    D_CHART_BIND_TEXT   = 3,  // one name, or a text
    D_CHART_BIND_COLOR  = 4   // one colour, as it is
};

// 1.2.2
// dj_chart_bound
//   struct: what a channel is by, found in the data.
struct dj_chart_bound
{
    enum dj_chart_bind_kind       kind;
    const struct dj_chart_column* column;
    const uint32_t*               places;  // where among its scale's names each
                                           // row's is; D_CHART_NO_NAME for
                                           // nowhere; NULL for a scale of
                                           // numbers
    double                        number;  // what is the same in every row, on
                                           // its scale
    const char*                   text;
    struct dj_color_rgba_u8       color;
};


//==============================================================================
// 2.  MARKS
//==============================================================================

// 2.1    The type
//------------------------------------------------------------------------------
// 2.1.1
struct dj_chart_mark;
struct dj_chart_pen;

// dj_chart_draw_fn
//   callback: draws some rows: one after another, or together where the mark
// joins them. Those that belong together are given together, in the order they
// have along the chart.
typedef void (*dj_chart_draw_fn)(
    const struct dj_chart_mark* _mark,
    const struct dj_chart_pen*  _pen,
    const uint32_t*             _rows,
    uint32_t                    _count
);

// 2.1.2
// dj_chart_ink
//   enum: what a mark is painted with whose colour is by nothing.
enum dj_chart_ink
{
    D_CHART_INK_SERIES = 0,  // the first of the colours for series
    D_CHART_INK_FIRST  = 1,  // what is read first
    D_CHART_INK_QUIET  = 2   // what is read second
};

// 2.1.3
// dj_chart_mark
//   struct: what the rows of a layer are drawn as, and how it looks. What a
// mark has no use for it does not read.
struct dj_chart_mark
{
    const char*           name;       // "boxes"
    dj_chart_draw_fn      draw;
    uint32_t              needs;      // the channels it is nothing without, a
                                      // bit each
    bool                  joins;      // its rows are drawn together: a line
    bool                  stands;     // it goes out from 0 to its number, where
                                      // that has no other end
    bool                  fills;      // it has the room there is about a place
    bool                  thin;       // it has no width: where the other way
                                      // has two ends or nothing it goes along
                                      // that, and does not stand
    bool                  spills;     // it goes past the plot, and room is made
                                      // for that: words
    enum dj_key2d_mark    key;        // what stands for it beside a key's words
    enum dj_chart_ink     ink;        // its paint, where no column says
    double                size;       // a dot's radius; the size of a text; 0
                                      // for what is common
    double                width;      // how wide its line is
    double                wide;       // how much of the room there is a box
                                      // has, up to 1
    double                round;      // how round a box's far corners are
    double                apart;      // the paper between boxes that touch
    double                opacity;
    enum dj_path2d_course course;     // how a line goes from point to point
    double                dashes[2];  // a dash of it and a gap; 0 for none
    bool                  whole;      // a box has all of its room, and not the
                                      // part of it that is used
    bool                  inside;     // words are on what has their row's
                                      // colour, and are to be read on that
    bool                  sparse;     // words that would lie on others are left
                                      // out
    double                dx;         // how far words are moved to the right
    double                dy;         // and down
    struct dj_number_text format;     // how a number is written
    bool                  percent;    // it is a part, and written as so many of
                                      // a hundred
    const void*           how;        // a program's own
};

// 2.1.4
/**
 * @brief A mark as it is until something is said of it.
 *
 * @param[in] _name  what it draws.
 * @param[in] _draw  what draws it.
 * @return it: one that needs x and y.
 */
D_STATIC_INLINE
struct dj_chart_mark
d_chart_mark_of(
    const char*      _name,
    dj_chart_draw_fn _draw
)
{
    struct dj_chart_mark mark;

    mark.name      = _name;
    mark.draw      = _draw;
    mark.needs     = (1u << (uint32_t)D_CHART_X) | (1u << (uint32_t)D_CHART_Y);
    mark.joins     = false;
    mark.stands    = false;
    mark.fills     = false;
    mark.thin      = false;
    mark.spills    = false;
    mark.key       = D_KEY2D_DOT;
    mark.ink       = D_CHART_INK_SERIES;
    mark.size      = 0.0;
    mark.width     = 2.0;
    mark.wide      = 1.0;
    mark.round     = 3.0;
    mark.apart     = 1.0;
    mark.opacity   = 1.0;
    mark.course    = D_PATH2D_COURSE_STRAIGHT;
    mark.dashes[0] = 0.0;
    mark.dashes[1] = 0.0;
    mark.whole     = false;
    mark.inside    = false;
    mark.sparse    = true;
    mark.dx        = 0.0;
    mark.dy        = 0.0;
    mark.format    = d_number_text_plain();
    mark.percent   = false;
    mark.how       = NULL;

    return mark;
}


//==============================================================================
// 3.  PENS
//==============================================================================

// 3.1    The type
//------------------------------------------------------------------------------
// 3.1.1
// dj_chart_pen
//   struct: what a mark draws with. It is the chart's, and only to be read.
struct dj_chart_pen
{
    struct dj_scene2d*           scene;
    const struct dj_look2d*      look;
    const struct dj_chart_space* space;
    struct dj_rect2d             plot;
    const struct dj_chart_frame* frame;   // the layer's rows
    const struct dj_chart_bound* bound;   // what each channel is by
    const struct dj_chart_scale* scales[D_CHART_SCALES];
    double                       used;    // how much of a name's room is used,
                                          // and not left between it and others
    double                       gap[2];  // how much of each way a place has
                                          // that is a number, for a mark that
                                          // fills it
    int                          amount;  // the way things stand along: 0 for
                                          // x, 1 for y, below 0 for neither
    uint32_t                     first;   // what the first row is called in the
                                          // scene; 0 for nothing
    struct dj_labels2d*          labels;  // where there are words already
};

// 3.2    What is in a row
//------------------------------------------------------------------------------
// 3.2.1
/**
 * @brief Whether anything was said of a channel.
 *
 * @param[in] _pen      the pen.
 * @param[in] _channel  the channel.
 * @return true if so.
 */
D_STATIC_INLINE
bool
d_chart_pen_has(
    const struct dj_chart_pen* _pen,
    enum dj_chart_channel      _channel
)
{
    return (_pen->bound[_channel].kind != D_CHART_BIND_NONE);
}

// 3.2.2
/**
 * @brief A row's number in a channel: for names, which of its scale's it is.
 *
 * @param[in] _pen      the pen.
 * @param[in] _channel  the channel.
 * @param[in] _row      the row.
 * @return it; not a number where it is missing, or nothing was said.
 */
double
d_chart_pen_value(
    const struct dj_chart_pen* _pen,
    enum dj_chart_channel      _channel,
    uint32_t                   _row
);

// 3.2.3
/**
 * @brief Which part of its scale's way a row is in a channel.
 *
 * @param[in] _pen      the pen.
 * @param[in] _channel  the channel.
 * @param[in] _row      the row.
 * @return it, from 0 to 1; not a number for one that has no place.
 */
double
d_chart_pen_share(
    const struct dj_chart_pen* _pen,
    enum dj_chart_channel      _channel,
    uint32_t                   _row
);

// 3.2.4
/**
 * @brief What is written in a row.
 *
 * @param[in]  _mark  how numbers are written.
 * @param[in]  _pen   the pen.
 * @param[in]  _row   the row.
 * @param[out] _out   receives it, terminated.
 * @return its length; 0 for nothing.
 */
size_t
d_chart_pen_text(
    const struct dj_chart_mark* _mark,
    const struct dj_chart_pen*  _pen,
    uint32_t                    _row,
    char                        _out[D_CHART_WORD]
);

// 3.3    Where it is
//------------------------------------------------------------------------------
// 3.3.1
// dj_chart_lies
//   enum: how a layer's things lie along one of the ways.
enum dj_chart_lies
{
    D_CHART_LIES_ALL   = 0,  // nothing is said: all along it
    D_CHART_LIES_SPAN  = 1,  // from one number to another
    D_CHART_LIES_NAMED = 2,  // in the room of a name
    D_CHART_LIES_AT    = 3   // at a number, or a time
};

// 3.3.2
/**
 * @brief How a layer's things lie along a way.
 *
 * @param[in] _pen  the pen.
 * @param[in] _way  which.
 * @return it.
 */
enum dj_chart_lies
d_chart_pen_lies(
    const struct dj_chart_pen* _pen,
    enum dj_chart_way          _way
);

// 3.3.3
/**
 * @brief Which way a line goes up and down, or an area is from its one line to
 *        its other: the way that has two ends, or that is an amount.
 *
 * @param[in] _pen  the pen.
 * @return it; the other is the one it goes along.
 */
enum dj_chart_way
d_chart_pen_out(
    const struct dj_chart_pen* _pen
);

// 3.3.4
/**
 * @brief Whether what a mark draws goes out from 0 along a way.
 *
 * @param[in] _mark  the mark.
 * @param[in] _pen   the pen.
 * @param[in] _way   which.
 * @return true if so.
 */
bool
d_chart_pen_stands(
    const struct dj_chart_mark* _mark,
    const struct dj_chart_pen*  _pen,
    enum dj_chart_way           _way
);

// 3.3.5
/**
 * @brief From where to where a row goes along a way: between its two numbers,
 *        over the room of its name, out from 0 to its number, or over the room
 *        there is about it.
 *
 * @param[in]  _mark  whether it stands, and how wide it is.
 * @param[in]  _pen   the pen.
 * @param[in]  _way   which.
 * @param[in]  _row   the row.
 * @param[out] _from  the one end, a part of the way.
 * @param[out] _to    the other.
 * @return false for one that has no place.
 */
bool
d_chart_pen_reach(
    const struct dj_chart_mark* _mark,
    const struct dj_chart_pen*  _pen,
    enum dj_chart_way           _way,
    uint32_t                    _row,
    double*                     _from,
    double*                     _to
);

// 3.3.6
/**
 * @brief Where along a way a row is, as one place: its number, the middle of
 *        its name's room, or of what it has of that.
 *
 * @param[in] _pen  the pen.
 * @param[in] _way  which.
 * @param[in] _row  the row.
 * @return the part; not a number for one that has no place.
 */
double
d_chart_pen_part(
    const struct dj_chart_pen* _pen,
    enum dj_chart_way          _way,
    uint32_t                   _row
);

// 3.3.7
/**
 * @brief Where a point is in the picture.
 *
 * @param[in] _pen  the pen.
 * @param[in] _x    which part of x's way it is.
 * @param[in] _y    which part of y's.
 * @return it.
 */
struct dj_point2d
d_chart_pen_place(
    const struct dj_chart_pen* _pen,
    double                     _x,
    double                     _y
);

// 3.3.8
/**
 * @brief Where a row is in the picture.
 *
 * @param[in]  _pen  the pen.
 * @param[in]  _row  the row.
 * @param[out] _out  receives it.
 * @return false for one that is nowhere.
 */
bool
d_chart_pen_point(
    const struct dj_chart_pen* _pen,
    uint32_t                   _row,
    struct dj_point2d*         _out
);

// 3.4    What it looks like
//------------------------------------------------------------------------------
// 3.4.1
/**
 * @brief What a row is painted with.
 *
 * @param[in] _mark  what it is where nothing says.
 * @param[in] _pen   the pen.
 * @param[in] _row   the row.
 * @return it; the look's paint for what has none, for one that is missing.
 */
struct dj_scene2d_paint
d_chart_pen_paint(
    const struct dj_chart_mark* _mark,
    const struct dj_chart_pen*  _pen,
    uint32_t                    _row
);

// 3.4.2
/**
 * @brief How large, how wide or how solid a row is drawn, by the scale of that.
 *
 * @param[in] _pen        the pen.
 * @param[in] _channel    D_CHART_SIZE, D_CHART_WIDTH or D_CHART_OPACITY.
 * @param[in] _row        the row.
 * @param[in] _otherwise  what it is where nothing is said.
 * @return it; 0 for one that is missing.
 */
double
d_chart_pen_much(
    const struct dj_chart_pen* _pen,
    enum dj_chart_channel      _channel,
    uint32_t                   _row,
    double                     _otherwise
);

// 3.4.3
/**
 * @brief The colour of a number, or of a name, on a scale of colours.
 *
 * @param[in] _scale  the scale, settled.
 * @param[in] _look   the look.
 * @param[in] _value  the number, or which name.
 * @return its paint; the look's for what has none, where it has no place.
 */
struct dj_scene2d_paint
d_chart_scale_paint(
    const struct dj_chart_scale* _scale,
    const struct dj_look2d*      _look,
    double                       _value
);

// 3.4.4
/**
 * @brief What a number is drawn as on a scale of sizes, widths or opacities.
 *
 * @param[in] _scale  the scale, settled.
 * @param[in] _at     which scale it is.
 * @param[in] _value  the number.
 * @return it; 0 for one that has no place.
 */
double
d_chart_scale_drawn(
    const struct dj_chart_scale* _scale,
    enum dj_chart_scale_at       _at,
    double                       _value
);

// 3.4.5
/**
 * @brief Which symbol a name has on a scale of them: one of its own, but for
 *        those past all the others, which have the last of them together.
 *
 * @param[in] _name  which name, by its place on the scale.
 * @return one for d_path2d_add_symbol.
 */
D_STATIC_INLINE
uint32_t
d_chart_symbol(
    uint32_t _name
)
{
    return (_name < D_PATH2D_SYMBOLS) ? _name : (D_PATH2D_SYMBOLS - 1u);
}

// 3.4.6
/**
 * @brief Which symbol a row is.
 *
 * @param[in] _pen  the pen.
 * @param[in] _row  the row.
 * @return one for d_path2d_add_symbol; the first where nothing is said.
 */
uint32_t
d_chart_pen_shape(
    const struct dj_chart_pen* _pen,
    uint32_t                   _row
);

// 3.5    Drawing
//------------------------------------------------------------------------------
// 3.5.1
/**
 * @brief Says of a thing that is drawn which row it is of, and how solid it is.
 *
 * @param[in]     _mark  how solid it is besides.
 * @param[in]     _pen   the pen.
 * @param[in]     _row   the row.
 * @param[in,out] _item  the thing.
 */
void
d_chart_pen_done(
    const struct dj_chart_mark* _mark,
    const struct dj_chart_pen*  _pen,
    uint32_t                    _row,
    struct dj_scene2d_item*     _item
);

// 3.5.2
/**
 * @brief Draws a box in the parts of the ways it goes over: a box in a flat
 *        space, and a part of a ring in a round one.
 *
 * @param[in] _pen    the pen.
 * @param[in] _box    the box, in parts.
 * @param[in] _apart  how much paper is between it and those beside it.
 * @return the thing, for its paint to be set; good until the next is drawn.
 */
struct dj_scene2d_item*
d_chart_pen_box(
    const struct dj_chart_pen* _pen,
    struct dj_rect2d           _box,
    double                     _apart
);

// 3.5.3
/**
 * @brief Draws a path that a mark has made, and frees it.
 *
 * @param[in]     _pen   the pen.
 * @param[in,out] _path  the path, in the picture.
 * @return the thing, for its paint to be set; good until the next is drawn.
 */
struct dj_scene2d_item*
d_chart_pen_path(
    const struct dj_chart_pen* _pen,
    struct dj_path2d*          _path
);

// 3.5.4
/**
 * @brief The line of a mark, as wide and as broken as it is.
 *
 * @param[in] _mark  the mark.
 * @param[in] _pen   the pen.
 * @param[in] _row   the row.
 * @return it.
 */
struct dj_scene2d_stroke
d_chart_pen_stroke(
    const struct dj_chart_mark* _mark,
    const struct dj_chart_pen*  _pen,
    uint32_t                    _row
);

D_EXTERN_C_END


#endif  // DJINTERP_C_CHART_PEN_H
