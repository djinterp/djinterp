/*******************************************************************************
* djinterp [render]                                              stage3d_plain.h
*
* The painter a stage has where nobody gives it another: C alone, for a program
* that links nothing else. Its lamps are the fine one's (stage3d_fine.h), its
* light is worked out at the points of a mesh and spread between them, and the
* one shadow it draws is that of the things on what they stand on; what one
* thing's shadow is on another, it leaves out.
*
* HOW TO USE
* ----------
*     struct dj_stage3d* stage = d_stage3d_new(d_stage3d_painter_plain());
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
* path:      /inc/djinterp/modules/render/c/stage3d_plain.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE PAINTER
    -----------
    1.  C's own
         1.  d_stage3d_painter_plain
*/

#ifndef DJINTERP_C_RENDER_STAGE3D_PLAIN_H
#define DJINTERP_C_RENDER_STAGE3D_PLAIN_H 1

// djinterp
#include "../../../c/djinterp.h"  // framework root
#include "./stage3d.h"            // dj_stage3d_painter


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  THE PAINTER
//==============================================================================

// 1.1    C's own
//------------------------------------------------------------------------------
// 1.1.1
/**
 * @brief C's own painter.
 *
 * @return the painter.
 */
const struct dj_stage3d_painter*
d_stage3d_painter_plain(void);

D_EXTERN_C_END


#endif  // DJINTERP_C_RENDER_STAGE3D_PLAIN_H
