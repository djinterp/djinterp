/*******************************************************************************
* djinterp [render]                                                  palette2d.c
*
*   Eight hues in two steps, a run of seven, and what lies between a paper and
* its ink (palette2d.h).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/render/c/palette2d.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/render/c/palette2d.h"  // its header
// std
#include <math.h>  // fmax, fmin
// djinterp
#include "../../../../../inc/djinterp/c/util/color/color_mix.h"  // d_color_rgba_u8_mix


//==============================================================================
// 1.  PALETTES
//==============================================================================

// PALE, BLACK
//   constants: the ink of a dark paper, and that of a light one.
#define PALE  0xEFEFEFu
#define BLACK 0x191919u

// LIGHT, DARK
//   constants: the hues of series, stepped for a light paper and for a dark
// one. Their order is what keeps neighbours apart; no other is as safe.
static const uint32_t LIGHT[D_PALETTE2D_SERIES] =
{
    0x257DE0u, 0xF47230u, 0x00B894u, 0xF2A600u,
    0xEE7FACu, 0x008A17u, 0x6A4CE2u, 0xEC4647u
};
static const uint32_t DARK[D_PALETTE2D_SERIES] =
{
    0x338CEDu, 0xE76624u, 0x00A888u, 0xD28E05u,
    0xE24D8Bu, 0x0AAC23u, 0x9887EFu, 0xEB6263u
};

// RAMP
//   constant: one hue from little to much, on a light paper; on a dark one it
// goes the other way, for little is always what is near the paper.
#define RAMP_STEPS 7u
static const uint32_t RAMP[RAMP_STEPS] =
{
    0xCCE3FDu, 0x9DC8F7u, 0x6AABF1u, 0x338CEDu, 0x2370CDu, 0x1757ACu,
    0x0E3D7Eu
};

/*
d_palette2d_make
  What is between them lies between the paper and the ink; the hues go by
which of the two is lighter.
*/
struct dj_palette2d
d_palette2d_make(
    struct dj_color_rgba_u8 _paper,
    struct dj_color_rgba_u8 _ink
)
{
    const struct dj_color_rgba_u8 pale  = d_color_rgba_u8_from_rgb_hex(PALE);
    const struct dj_color_rgba_u8 black = d_color_rgba_u8_from_rgb_hex(BLACK);
    struct dj_palette2d           palette;  // filled before it is read

    palette.dark   = (d_color_rgba_u8_contrast(_paper,
                                               pale) > d_color_rgba_u8_contrast(
                                                           _paper,
                                                           black));
    palette.paper  = _paper;
    palette.ink    = _ink;
    palette.quiet  = d_color_rgba_u8_mix(_ink,
                                         _paper,
                                         0.36);
    palette.grid   = d_color_rgba_u8_mix(_paper,
                                         _ink,
                                         0.10);
    palette.axis   = d_color_rgba_u8_mix(_paper,
                                         _ink,
                                         0.27);
    palette.other  = d_color_rgba_u8_mix(_paper,
                                         _ink,
                                         0.45);
    palette.low    =
        d_color_rgba_u8_from_rgb_hex((palette.dark) ? 0x338CEDu : 0x2370CDu);
    palette.middle =
        d_color_rgba_u8_from_rgb_hex((palette.dark) ? 0x383838u : 0xEFEFEFu);
    palette.high   =
        d_color_rgba_u8_from_rgb_hex((palette.dark) ? 0xEB6263u : 0xDC3C3Du);
    palette.ramped = false;
    palette.little =
        d_color_rgba_u8_from_rgb_hex(RAMP[(palette.dark)
                                          ? (RAMP_STEPS - 1u)
                                          : 0u]);
    palette.much   =
        d_color_rgba_u8_from_rgb_hex(RAMP[(palette.dark)
                                          ? 0u
                                          : (RAMP_STEPS - 1u)]);

    for (uint32_t at = 0u; at < D_PALETTE2D_SERIES; ++at)
    {
        palette.series[at] =
            d_color_rgba_u8_from_rgb_hex((palette.dark) ? DARK[at] : LIGHT[at]);
    }

    return palette;
}

/*
d_palette2d_of_paper
  Near white, or near black.
*/
struct dj_palette2d
d_palette2d_of_paper(
    struct dj_color_rgba_u8 _paper
)
{
    const struct dj_color_rgba_u8 pale  = d_color_rgba_u8_from_rgb_hex(PALE);
    const struct dj_color_rgba_u8 black = d_color_rgba_u8_from_rgb_hex(BLACK);

    return d_palette2d_make(_paper,
                            d_color_rgba_u8_readable_on(_paper,
                                                        black,
                                                        pale));
}

/*
d_palette2d_ramp
  Between the steps of the hue, as the eye goes.
*/
struct dj_color_rgba_u8
d_palette2d_ramp(
    const struct dj_palette2d* _palette,
    double                     _t
)
{
    const double   t    = fmin(1.0,
                               fmax(0.0,
                                    _t));
    const double   at   =
        ((_palette->dark) ? (1.0 - t) : t) * (double)(RAMP_STEPS - 1u);
    const uint32_t step =
        (at >= (double)(RAMP_STEPS - 1u)) ? (RAMP_STEPS - 2u) : (uint32_t)at;

    if (_palette->ramped)
    {
        return d_color_rgba_u8_mix(_palette->little,
                                   _palette->much,
                                   t);
    }

    return d_color_rgba_u8_mix(d_color_rgba_u8_from_rgb_hex(RAMP[step]),
                               d_color_rgba_u8_from_rgb_hex(RAMP[step + 1u]),
                               at - (double)step);
}

/*
d_palette2d_diverging
  From a grey that says nothing to one of two hues.
*/
struct dj_color_rgba_u8
d_palette2d_diverging(
    const struct dj_palette2d* _palette,
    double                     _t
)
{
    const double t = fmin(1.0,
                          fmax(-1.0,
                               _t));

    return (t < 0.0) ? d_color_rgba_u8_mix(_palette->middle,
                                           _palette->low,
                                           -t) : d_color_rgba_u8_mix(
                                                     _palette->middle,
                                                     _palette->high,
                                                     t);
}

/*
d_palette2d_ink_on
  White, where it stands out enough.
*/
struct dj_color_rgba_u8
d_palette2d_ink_on(
    struct dj_color_rgba_u8 _color
)
{
    const struct dj_color_rgba_u8 white =
        d_color_rgba_u8_from_rgb_hex(0xFFFFFFu);

    // white on all but the palest, which is what people take for contrast
    return (d_color_rgba_u8_contrast(_color,
                                     white) >= 2.4)
           ? white
           : d_color_rgba_u8_from_rgb_hex(0x0B0B0Bu);
}
