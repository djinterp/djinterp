/*******************************************************************************
* djinterp [utility]                                             color_convert.c
*
* External-definition unit for color_convert.h.
*   The cross-model conversion bodies live in the header as `inline`; this unit
* re-declares their prototypes so one out-of-line external definition of each is
* emitted for the compiled C library (no effect under D_COLOR_HEADER_ONLY). See
* color_common.h for the rationale.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/util/color/color_convert.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.20
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../../inc/djinterp/c/util/color/color_convert.h"  // corresponding header
// djinterp
#include "../../../../../inc/djinterp/c/util/color/color_hsl.h"  // dj_color_hsl
#include "../../../../../inc/djinterp/c/util/color/color_rgb.h"  // dj_color_rgb
#include "../../../../../inc/djinterp/c/util/color/color_hsv.h"  // dj_color_hsv
#include "../../../../../inc/djinterp/c/util/color/color_cmyk.h"  // dj_color_cmyk
#include "../../../../../inc/djinterp/c/util/color/color_ycbcr.h"  // dj_color_ycbcr
#include "../../../../../inc/djinterp/c/util/color/color_lab.h"  // dj_color_xyz

#ifndef D_COLOR_HEADER_ONLY


float
d_color_hsl_hue_to_rgb(
    float _p,
    float _q,
    float _t
);
struct dj_color_hsl
d_color_convert_rgb_to_hsl(
    struct dj_color_rgb _rgb
);
struct dj_color_rgb
d_color_convert_hsl_to_rgb(
    struct dj_color_hsl _hsl
);
struct dj_color_hsv
d_color_convert_rgb_to_hsv(
    struct dj_color_rgb _rgb
);
struct dj_color_rgb
d_color_convert_hsv_to_rgb(
    struct dj_color_hsv _hsv
);
struct dj_color_hsv
d_color_convert_hsl_to_hsv(
    struct dj_color_hsl _hsl
);
struct dj_color_hsl
d_color_convert_hsv_to_hsl(
    struct dj_color_hsv _hsv
);
struct dj_color_cmyk
d_color_convert_rgb_to_cmyk(
    struct dj_color_rgb _rgb
);
struct dj_color_rgb
d_color_convert_cmyk_to_rgb(
    struct dj_color_cmyk _cmyk
);
struct dj_color_ycbcr
d_color_convert_rgb_to_ycbcr(
    struct dj_color_rgb _rgb
);
struct dj_color_rgb
d_color_convert_ycbcr_to_rgb(
    struct dj_color_ycbcr _ycbcr
);
struct dj_color_xyz
d_color_convert_rgb_to_xyz(
    struct dj_color_rgb _rgb
);
struct dj_color_rgb
d_color_convert_xyz_to_rgb(
    struct dj_color_xyz _xyz
);
struct dj_color_lab
d_color_convert_xyz_to_lab(
    struct dj_color_xyz _xyz
);
struct dj_color_xyz
d_color_convert_lab_to_xyz(
    struct dj_color_lab _lab
);
struct dj_color_lab
d_color_convert_rgb_to_lab(
    struct dj_color_rgb _rgb
);
struct dj_color_rgb
d_color_convert_lab_to_rgb(
    struct dj_color_lab _lab
);


#endif  // D_COLOR_HEADER_ONLY
