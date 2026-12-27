/*******************************************************************************
* djinterp [render]                                         surface2d_internal.h
*
*   Two bytes' arithmetic that surface2d.c and raster2d.c both do for every
* pixel. Nothing installs it.
*
* HOW TO USE
* ----------
*   Include it from one of the two. d_surface2d_internal_scale is a byte taken
* as a part of 255; d_surface2d_internal_cover is how much a mask covers one
* pixel.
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
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/render/c/surface2d_internal.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  BYTES
    -----
    1.  Parts
         1.  d_surface2d_internal_scale
         2.  d_surface2d_internal_cover
*/

#ifndef DJINTERP_C_RENDER_SURFACE2D_INTERNAL_H
#define DJINTERP_C_RENDER_SURFACE2D_INTERNAL_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../inc/djinterp/modules/render/c/surface2d.h"  // masks
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint8_t, uint32_t


//==============================================================================
// 1.  BYTES
//==============================================================================

// 1.1    Parts
//------------------------------------------------------------------------------
// 1.1.1
/**
 * @brief A byte times a part of 255, to the nearest: _value * _part / 255
 *        without a division.
 *
 * @param[in] _value  the byte.
 * @param[in] _part   the part, 0 to 255.
 * @return the product, no more than either.
 */
D_STATIC_INLINE
uint8_t
d_surface2d_internal_scale(
    uint8_t _value,
    uint8_t _part
)
{
    const uint32_t product = ((uint32_t)_value * (uint32_t)_part) + 128u;

    return (uint8_t)((product + (product >> 8)) >> 8);
}

// 1.1.2
/**
 * @brief How much of a pixel a mask covers.
 *
 * @param[in] _mask  the mask.
 * @param[in] _x     the pixel's column.
 * @param[in] _y     its row.
 * @return 0 to 255; 0 outside the mask.
 */
D_STATIC_INLINE
uint8_t
d_surface2d_internal_cover(
    const struct dj_mask2d* _mask,
    long                    _x,
    long                    _y
)
{
    const long x = _x - _mask->x;
    const long y = _y - _mask->y;

    if ( (x < 0)                      ||
         (y < 0)                      ||
         ((size_t)x >= _mask->width)  ||
         ((size_t)y >= _mask->height) )
    {
        return 0u;
    }

    return _mask->cover[((size_t)y * _mask->width) + (size_t)x];
}


#endif  // DJINTERP_C_RENDER_SURFACE2D_INTERNAL_H
