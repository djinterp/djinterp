/*******************************************************************************
* djinterp [tools]                                                  colormap.hpp
*
*   Colormaps: piecewise-linear colour ramps that turn a normalised metric in
* [0, 1] into a colour. A colormap is a list of stops, each a position and a
* colour; sampling between two stops interpolates through the colour module's
* lerp, so the colour math lives in one place. Presets cover the common cases:
* cool_warm (the module's original heat ramp, and the default), a
* yellow-orange-red ramp for light backgrounds, and greyscale. Stop colours
* are display colours, as the frontends draw them.
*
* HOW TO USE
* ----------
*   Take a preset, colormap::cool_warm(), yellow_orange_red() or grayscale(), or
* list stops sorted by position; sample(t) is the colour at a metric t in [0,
* 1], and sample(t, alpha) the same with an opacity. A config's colors is the
* colormap its cells, field and path are drawn in, and a DFieldScale (draw.hpp)
* pairs one with a value range. heat_color(t, alpha) is cool_warm, for a caller
* without a configuration.
*
* OPTIONS
* -------
*   A colormap's stops: each a position in [0, 1] and a display colour, sorted
* by position. A metric past either end takes that end's colour; a colormap with
* no stops samples as black.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++17 the file is empty rather
* than an error (D_ENV_LANG_IS_CPP17_OR_HIGHER), as every header of
* djinterp::ui's is, though the module's own floor is C++11: the FLOOR note
* below says why.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/tools/ui/colormap.hpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.06.20
*                                                            revised: 2026.12.31
*******************************************************************************/

#ifndef DJINTERP_TOOLS_UI_COLORMAP_HPP
#define DJINTERP_TOOLS_UI_COLORMAP_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (README
// rule 5); its module's floor is C++11, but math/geometry/geometry_common.hpp,
// which it reaches, needs C++17. The owner's ruling: compile at every level
// first; port down only where something needs it.
#include "../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>  // std::size_t
#include <vector>   // std::vector
// djinterp [ui]
#include "./types.hpp"  // DScalar, DRgb, DRgba, lerp, channel_t


NS_DJINTERP
NS_UI

// DColormapStop
//   struct: one control point of a colormap - the colour at position `at`,
// in [0, 1].
struct DColormapStop
{
    DScalar at = 0.0;
    DRgb    color;
};

// DColormap
//   struct: a colour ramp through `stops`, which must be sorted by position.
// Metrics below the first stop take its colour and above the last take the
// last's; a colormap with no stops samples as black.
struct DColormap
{
    std::vector<DColormapStop> stops;

    /**
     * @brief Samples the colour at a normalised metric.
     *
     * @param[in] _t  the metric, normalised.
     * @return the two stops around it mixed linearly; the first's colour below
     *         the first stop and the last's above the last; black with no
     *         stops.
     */
    D_NODISCARD
    DRgb sample(
        DScalar _t
    ) const
    {
        // no stops, no colour
        if (stops.empty())
        {
            return DRgb(0.0f,
                        0.0f,
                        0.0f);
        }

        // at or below the first stop: its colour
        if (_t <= stops.front().at)
        {
            return stops.front().color;
        }

        // find the pair of stops around _t
        for (std::size_t i = 1; i < stops.size(); ++i)
        {
            // the stop at or past _t, and the one before it
            if (_t <= stops[i].at)
            {
                const DColormapStop& lo   = stops[i - 1];
                const DColormapStop& hi   = stops[i];
                const DScalar        span = hi.at - lo.at;
                const DScalar        u    =
                    (span > static_cast<DScalar>(0))
                        ? ((_t - lo.at) / span)
                        : static_cast<DScalar>(1);

                return lerp(lo.color,
                            hi.color,
                            static_cast<channel_t>(u));
            }
        }

        return stops.back().color;
    }

    /**
     * @brief Samples the colour at a normalised metric, with an opacity.
     *
     * @param[in] _t      the metric, normalised.
     * @param[in] _alpha  the opacity.
     * @return the colour.
     */
    D_NODISCARD
    DRgba sample(
        DScalar _t,
        DScalar _alpha
    ) const
    {
        return DRgba(sample(_t),
                     static_cast<channel_t>(_alpha));
    }

    /**
     * @brief Makes blue through purple to red: the module's original heat ramp.
     *
     * @return the colormap.
     */
    D_NODISCARD static
    DColormap cool_warm()
    {
        return DColormap{ { { 0.0, DRgb(0.20f,
                                        0.30f,
                                        0.90f) },
                            { 1.0, DRgb(0.90f,
                                        0.25f,
                                        0.20f) } } };
    }

    /**
     * @brief Makes pale yellow through orange to dark red, for light
     *        backgrounds: low values stay close to the page and high ones stand
     *        out.
     *
     * @return the colormap.
     *
     * Its stops are worked out in OKLCH, to two decimals: from one to the next
     * the lightness falls by 0.13, from 0.96, and the hue turns by 19 degrees,
     * from 102; the chroma is near the most that a display holds there.
     */
    D_NODISCARD static
    DColormap yellow_orange_red()
    {
        return DColormap{ { { 0.00, DRgb(0.98f,
                                         0.96f,
                                         0.74f) },
                            { 0.25, DRgb(0.96f,
                                         0.74f,
                                         0.28f) },
                            { 0.50, DRgb(0.87f,
                                         0.53f,
                                         0.12f) },
                            { 0.75, DRgb(0.75f,
                                         0.32f,
                                         0.05f) },
                            { 1.00, DRgb(0.61f,
                                         0.06f,
                                         0.09f) } } };
    }

    /**
     * @brief Makes black to white.
     *
     * @return the colormap.
     */
    D_NODISCARD static
    DColormap grayscale()
    {
        return DColormap{ { { 0.0, DRgb(0.0f,
                                        0.0f,
                                        0.0f) },
                            { 1.0, DRgb(1.0f,
                                        1.0f,
                                        1.0f) } } };
    }
};

NS_INTERNAL

    /**
     * @brief Samples the default ramp, cool_warm, at a normalised metric with
     *        an opacity: for callers without a configuration to hand.
     *
     * @param[in] _t      the metric, normalised.
     * @param[in] _alpha  the opacity.
     * @return the colour.
     */
    D_NODISCARD inline
    DRgba
    heat_color(
        DScalar _t,
        DScalar _alpha
    )
    {
        return DColormap::cool_warm().sample(_t,
                                             _alpha);
    }

NS_END  // internal

NS_END  // ui
NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_TOOLS_UI_COLORMAP_HPP
