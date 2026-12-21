/*******************************************************************************
* djinterp [tools]                                                    config.hpp
*
*   The configuration model (roadmap phase 1b): the declarative description of
* a visualization.  Every knob a frontend exposes maps to a field here, grouped
* into one sub-struct per concern and assembled into the top-level `config`.
* This is the single source of truth the interactive UI, the file exporter, and
* the DSL all drive.
*
* HOW TO USE
* ----------
*   Make a config, change the fields you need, and hand it to a lens's build or
* to a visualization; every field has a usable default. The same config drives
* the live frontend and the file export.
*
* OPTIONS
* -------
*   colors, the colormap for cells, fields and paths (cool_warm). layout:
* coords, the shape, the spacing between shapes, visible_levels (above 1, the
* slice lens nests finer levels around the path's end) and shapes_per_level, the
* branching at each. shape: its colour and opacity, and filled faces behind the
* wireframe. gridlines and line: their colour, thickness and style. axes: the
* labels, lines and scales drawn, and whether discrete axes may show. lens: the
* mode and the display axes, empty for the first ones. interaction: hover, and
* the highlight and selection colours. time: playback, and the speeds offered.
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
* path:      /inc/djinterp/tools/ui/config.hpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.06.18
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_TOOLS_UI_CONFIG_HPP
#define DJINTERP_TOOLS_UI_CONFIG_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (README
// rule 5); its module's floor is C++11, but math/geometry/geometry_common.hpp,
// which it reaches, needs C++17. The owner's ruling: compile at every level
// first; port down only where something needs it.
#include "../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>  // std::size_t
#include <vector>   // std::vector
// djinterp
#include "./colormap.hpp"  // DColormap
#include "./types.hpp"     // DScalar, DRgba, enums
// re_std
#include "../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint32_t


NS_DJINTERP
NS_UI

// DLayoutConfig
//   struct: how the grid of shapes is laid out and subdivided.  `spacing` is
// the gap between adjacent shapes; `shapes_per_level` is the per-level
// branching factor (one entry per level, empty = a uniform default chosen by
// the geometry layer); `visible_levels` is the focus-plus-context depth — how
// many LOD levels are rendered at once around the focus.
struct DLayoutConfig
{
    DCoordinateSystem             coords         = DCoordinateSystem::cartesian;
    DShapeKind                    shape          = DShapeKind::cube;
    DScalar                       spacing        = 0.0;
    re_std::uint32_t              visible_levels = 1;
    std::vector<re_std::uint32_t> shapes_per_level;
};

// DShapeStyle
//   struct: the appearance of each shape.  `color.a` is the shape's opacity;
// `filled` adds translucent faces behind the wireframe (off keeps a pure
// wireframe).
struct DShapeStyle
{
    DRgba color  = DRgba{ 0.50f, 0.60f, 0.90f, 0.35f };
    bool  filled = false;
};

// DGridlineConfig
//   struct: the appearance of the grid lines.  `color.a` is their opacity;
// `fade_distance` is the depth over which lines fade out (0 disables fading).
struct DGridlineConfig
{
    bool       enabled       = true;
    DScalar    thickness     = 1.0;
    DLineStyle style         = DLineStyle::solid;
    DRgba      color         = DRgba{ 0.60f, 0.70f, 0.90f, 0.50f };
    DScalar    fade_distance = 0.0;
};

// DLineConfig
//   struct: the appearance of a drawn path.  `color.a` is its opacity.
struct DLineConfig
{
    DRgba      color     = DRgba{ 0.90f, 0.20f, 0.20f, 1.0f };
    DScalar    thickness = 2.0;
    DLineStyle style     = DLineStyle::solid;
};

// DAxisDisplayConfig
//   struct: which per-axis decorations are drawn, and whether discrete axes
// may be displayed.
struct DAxisDisplayConfig
{
    bool show_labels    = true;
    bool show_lines     = true;
    bool show_scales    = true;
    bool allow_discrete = true;
};

// DLensConfig
//   struct: the active lens mode and the axes it maps onto the rendered
// dimensions (for slice / projection / heatmap, typically up to three).
struct DLensConfig
{
    DLensMode                mode = DLensMode::slice;
    std::vector<std::size_t> axes;
};

// DInteractionConfig
//   struct: hover / picking behaviour and the colours that mark cells - the
// `highlight_color` for a hovered (or lens-highlighted) cell, and the distinct
// `selection_color` for the clicked, persistently selected cell.
struct DInteractionConfig
{
    bool  hover_enabled   = true;
    DRgba highlight_color = DRgba{ 1.0f, 0.80f, 0.10f, 0.80f };
    DRgba selection_color = DRgba{ 0.25f, 0.95f, 0.45f, 0.90f };
};

// DTimeConfig
//   struct: whether the time axis is active and the set of playback speeds
// offered (as multipliers of real time).
struct DTimeConfig
{
    bool                 enabled = false;
    std::vector<DScalar> speeds  = { 0.25, 0.5, 1.0, 2.0, 4.0 };
};

// DConfig
//   struct: the complete, declarative description of a visualization.  Every
// knob a frontend exposes maps to a field here; this is the single source of
// truth that the interactive UI, the file exporter, and the DSL all drive.
// `colors` maps normalised metrics to colour for cells, fields, and paths.
struct DConfig
{
    ui::DColormap        colors = ui::DColormap::cool_warm();

    DLayoutConfig      layout;
    DShapeStyle        shape;
    DGridlineConfig    gridlines;
    DLineConfig        line;
    DAxisDisplayConfig axes;
    DLensConfig        lens;
    DInteractionConfig interaction;
    DTimeConfig        time;
};

NS_END  // ui
NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_TOOLS_UI_CONFIG_HPP
