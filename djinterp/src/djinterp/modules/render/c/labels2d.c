/*******************************************************************************
* djinterp [render]                                                   labels2d.c
*
*   A row of the boxes that are taken (labels2d.h).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/render/c/labels2d.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/render/c/labels2d.h"  // its header
// std
#include <stdlib.h>  // free
// djinterp
#include "./render_room.h"  // d_render_internal_room


//==============================================================================
// 1.  LABELS
//==============================================================================

/*
d_labels2d_release
  One block.
*/
void
d_labels2d_release(
    struct dj_labels2d* _labels
)
{
    free(_labels->taken);
    d_labels2d_init(_labels,
                    _labels->within);

    return;
}

/*
d_labels2d_is_free
  Every one is looked at.
*/
bool
d_labels2d_is_free(
    const struct dj_labels2d* _labels,
    struct dj_rect2d          _box,
    double                    _apart
)
{
    const struct dj_rect2d* in = &_labels->within;

    if ( (!d_rect2d_is_none(*in)) &&
         ( (_box.x0 < in->x0)  ||
           (_box.x1 > in->x1)  ||
           (_box.y0 < in->y0)  ||
           (_box.y1 > in->y1) ) )
    {
        return false;
    }

    const struct dj_rect2d wide = d_rect2d_grow(_box,
                                                _apart);

    for (uint32_t at = 0u; at < _labels->count; ++at)
    {
        if (d_rect2d_overlap(wide,
                             _labels->taken[at]))
        {
            return false;
        }
    }

    return true;
}

/*
d_labels2d_take
  At the end of the row.
*/
bool
d_labels2d_take(
    struct dj_labels2d* _labels,
    struct dj_rect2d    _box
)
{
    if (!d_render_internal_room((void**)&_labels->taken,
                                &_labels->room,
                                (size_t)_labels->count + 1u,
                                sizeof(struct dj_rect2d)))
    {
        _labels->lost = true;

        return false;
    }

    _labels->taken[_labels->count] = _box;
    _labels->count                += 1u;

    return true;
}

/*
d_labels2d_try
  One after the other.
*/
bool
d_labels2d_try(
    struct dj_labels2d* _labels,
    struct dj_rect2d    _box,
    double              _apart
)
{
    return ( (d_labels2d_is_free(_labels,
                                 _box,
                                 _apart)) &&
             (d_labels2d_take(_labels,
                              _box)) );
}

/*
d_labels2d_beside
  One side after another.
*/
bool
d_labels2d_beside(
    struct dj_labels2d*      _labels,
    struct dj_rect2d         _of,
    struct dj_point2d        _size,
    double                   _gap,
    const struct dj_point2d* _lines,
    uint32_t                 _line_count,
    struct dj_rect2d*        _out
)
{
    const double x = (_of.x0 + _of.x1) / 2.0;
    const double y = (_of.y0 + _of.y1) / 2.0;

    // every side twice: off the lines, and then on them
    for (uint32_t turn = 0u; turn < 8u; ++turn)
    {
        const uint32_t         side    = turn % 4u;
        const double           left    =
            (side == 0u)
            ? (_of.x1 + _gap)
            : (side == 1u)
            ? (_of.x0 - _gap - _size.x)
            : (x - (_size.x / 2.0));
        const double           top     =
            (side < 2u)
            ? (y - (_size.y / 2.0))
            : (side == 2u)
            ? (_of.y0 - _gap - _size.y)
            : (_of.y1 + _gap);
        const struct dj_rect2d box     = d_rect2d_make(left,
                                                       top,
                                                       _size.x,
                                                       _size.y);
        bool                   crossed = false;

        for (uint32_t at = 0u; ( (turn < 4u) &&
                                 (at < _line_count) ); ++at)
        {
            crossed = ( (crossed) ||
                        (d_rect2d_line_within(box,
                                              _lines[at * 2u],
                                              _lines[(at * 2u) + 1u]) > 0.0) );
        }

        if ( (!crossed) &&
             (d_labels2d_try(_labels,
                             box,
                             0.0)) )
        {
            *_out = box;

            return true;
        }
    }

    return false;
}
