/*******************************************************************************
* djinterp [render]                                               stage3d_fine.h
*
* The painter of a stage that is the module's 3D renderer (cpp/draw.hpp): soft
* shadows of one thing on another, light that is worked out at every pixel. It
* is C to who calls it and C++17 within (src's cpp/stage3d_fine.cpp), so it is
* in a library of its own, which a program in C links with a C++ compiler; one
* that does without it has C's own painter (stage3d_plain.h).
*
* HOW TO USE
* ----------
*     struct dj_stage3d* stage = d_stage3d_new(d_stage3d_painter_fine());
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
* path:      /inc/djinterp/modules/render/c/stage3d_fine.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE PAINTER
    -----------
    1.  The 3D renderer
         1.  d_stage3d_painter_fine
*/

#ifndef DJINTERP_C_RENDER_STAGE3D_FINE_H
#define DJINTERP_C_RENDER_STAGE3D_FINE_H 1

// djinterp
#include "../../../c/djinterp.h"  // framework root
#include "./stage3d.h"            // dj_stage3d_painter


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  THE PAINTER
//==============================================================================

// 1.1    The 3D renderer
//------------------------------------------------------------------------------
// 1.1.1
/**
 * @brief The painter that is the module's 3D renderer.
 *
 * @return the painter.
 */
const struct dj_stage3d_painter*
d_stage3d_painter_fine(void);

D_EXTERN_C_END


#endif  // DJINTERP_C_RENDER_STAGE3D_FINE_H
