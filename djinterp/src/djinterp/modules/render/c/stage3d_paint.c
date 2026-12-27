/*******************************************************************************
* djinterp [render]                                              stage3d_paint.c
*
*   Pixels softened (stage3d_paint.h).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/render/c/stage3d_paint.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "./stage3d_paint.h"  // corresponding header
// std
#include <stdlib.h>  // calloc, free


//==============================================================================
// 1.  PIXELS
//==============================================================================

/**
 * @brief Gives every pixel of a line the mean of those about it. What is past
 *        an end is as the end is.
 *
 * @param[in,out] _from   its first.
 * @param[in]     _far    how many there are.
 * @param[in]     _step   from one to the next.
 * @param[in]     _reach  how far about it.
 * @param[in,out] _line   room for as many.
 */
static
void
d_internal_stage3d_soften_line(
    float* _from,
    size_t _far,
    size_t _step,
    size_t _reach,
    float* _line
)
{
    const float share = (float)((2u * _reach) + 1u);
    float       sum   = 0.0f;

    for (size_t at = 0u; at < _far; ++at)
    {
        _line[at] = _from[at * _step];
    }

    for (size_t at = 0u; at <= (2u * _reach); ++at)
    {
        const size_t place = (at > _reach) ? (at - _reach) : 0u;

        sum += _line[(place < _far) ? place : (_far - 1u)];
    }

    for (size_t at = 0u; at < _far; ++at)
    {
        const size_t next = at + _reach + 1u;

        _from[at * _step] = sum / share;
        sum              +=
            _line[(next < _far)
                  ? next
                  : (_far - 1u)] - _line[(at > _reach)
                  ? (at - _reach)
                  : 0u];
    }

    return;
}

/*
d_stage3d_internal_soften
  A sum that goes along with them.
*/
bool
d_stage3d_internal_soften(
    float* _all,
    size_t _width,
    size_t _height,
    size_t _reach
)
{
    float* line = (float*)calloc(((_width > _height) ? _width : _height) + 1u,
                                 sizeof(float));

    for (size_t row = 0u; ( (line)         &&
                            (_width > 0u)  &&
                            (row < _height) ); ++row)
    {
        d_internal_stage3d_soften_line(&_all[row * _width],
                                       _width,
                                       1u,
                                       _reach,
                                       line);
    }

    for (size_t column = 0u; ( (line)          &&
                               (_height > 0u)  &&
                               (column < _width) ); ++column)
    {
        d_internal_stage3d_soften_line(&_all[column],
                                       _height,
                                       _width,
                                       _reach,
                                       line);
    }

    free(line);

    return (line != NULL);
}
