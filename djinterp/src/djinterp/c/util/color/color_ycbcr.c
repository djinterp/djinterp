/*******************************************************************************
* djinterp [utility]                                               color_ycbcr.c
*
* External-definition unit for color_ycbcr.h.
*   The YCbCr bodies live in the header as `inline`; this unit re-declares their
* prototypes so one out-of-line external definition of each is emitted for the
* compiled C library (no effect under D_COLOR_HEADER_ONLY). See color_common.h
* for the rationale.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/util/color/color_ycbcr.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.20
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../../inc/djinterp/c/util/color/color_ycbcr.h"  // corresponding header

#ifndef D_COLOR_HEADER_ONLY


struct dj_color_ycbcr
d_color_ycbcr_make(
    float _y,
    float _cb,
    float _cr
);
bool
d_color_ycbcr_is_valid(
    struct dj_color_ycbcr _ycbcr
);
struct dj_color_ycbcr
d_color_ycbcr_clamp(
    struct dj_color_ycbcr _ycbcr
);


#endif  // D_COLOR_HEADER_ONLY
