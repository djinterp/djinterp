/*******************************************************************************
* djinterp [render]                                              stage3d_paint.h
*
* What drawing a stage takes that is not a painter's own: pixels softened.
* Nothing installs it.
*
* HOW TO USE
* ----------
*     d_stage3d_internal_soften(shade, width, height, 2u);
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
* path:      /src/djinterp/modules/render/c/stage3d_paint.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  PIXELS
    ------
    1.  Softening them
         1.  d_stage3d_internal_soften
*/

#ifndef DJINTERP_C_RENDER_STAGE3D_PAINT_H
#define DJINTERP_C_RENDER_STAGE3D_PAINT_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "../../../../../inc/djinterp/c/djinterp.h"  // framework root


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  PIXELS
//==============================================================================

// 1.1    Softening them
//------------------------------------------------------------------------------
// 1.1.1
/**
 * @brief Gives every pixel the mean of those about it, along the rows and then
 *        along the columns.
 *
 * @param[in,out] _all     the pixels, row by row.
 * @param[in]     _width   how many across.
 * @param[in]     _height  how many down.
 * @param[in]     _reach   how far about each.
 * @return true, or false without memory.
 */
bool
d_stage3d_internal_soften(
    float* _all,
    size_t _width,
    size_t _height,
    size_t _reach
);

D_EXTERN_C_END


#endif  // DJINTERP_C_RENDER_STAGE3D_PAINT_H
