/*******************************************************************************
* djinterp [tools]                                                     scene.hpp
*
*   The scene intermediate representation (roadmap phase 1c): the shared,
* render-space description of a single frame that a lens produces and any
* renderer consumes.  Positions and bounds use the render3d vector types, but
* nothing here knows how a frame is viewed or drawn — no camera, projection,
* or UI-framework notion — just positioned cells, a styled path, an optional
* scalar field, and per-axis decorations.
*
* HOW TO USE
* ----------
*   A lens produces one for one frame, and a renderer reads it; nothing in it
* knows how it will be viewed. dimensions is 1, 2 or 3; cells are the shapes
* placed in render space; path is the frame's path; field is the heatmap lens's
* grid of values, row by row, NaN where a cell has none, and absent from the
* slice lens; axes are each displayed axis's label and ticks; bounds boxes them
* all. project_scene and layout_field (draw.hpp) draw it.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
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
* path:      /inc/djinterp/tools/ui/scene.hpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.06.18
*                                                            revised: 2026.12.23
*******************************************************************************/

#ifndef DJINTERP_TOOLS_UI_SCENE_HPP
#define DJINTERP_TOOLS_UI_SCENE_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (README
// rule 5); its module's floor is C++11, but math/geometry/geometry_common.hpp,
// which it reaches, needs C++17. The owner's ruling: compile at every level
// first; port down only where something needs it.
#include "../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "../../cpp/functional/maybe.hpp"  // DMaybe<T>
#include "./types.hpp"                     // DVec, DAabb3, DRgba
#include "./state.hpp"                     // DCellAddress
// re_std
#include "../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint32_t


NS_DJINTERP
NS_UI

// DRenderCell
//   struct: one shape resolved into render space, ready to draw — its LOD
// `level`, centre `position` (z is 0 in 2-D scenes), edge `size`, resolved
// `color` (opacity in the alpha channel), highlight flag, a back-reference to
// the `source` data cell, and that cell's metric `value` (empty when none).
struct DRenderCell
{
    re_std::uint32_t level       = 0;
    DVec<3, DScalar> position;
    DScalar          size        = 1.0;
    DRgba            color;
    bool             highlighted = false;
    DCellAddress     source;
    DMaybe<DScalar>   value;
};

// DRenderPathNode
//   struct: one vertex of a drawn path in render space, with its resolved
// colour.
struct DRenderPathNode
{
    DVec<3, DScalar> position;
    DRgba            color;
};

// DRenderPath
//   struct: an optimum path resolved into render space — its vertices plus the
// resolved stroke thickness and style.
struct DRenderPath
{
    std::vector<DRenderPathNode> nodes;
    DScalar                      thickness = 1.0;
    DLineStyle                   style     = DLineStyle::solid;
};

// DScalarField
//   struct: a dense 2-D grid of scalar values (row-major, `width` by `height`)
// used by the heatmap lens; the renderer maps values to colour.  `min_value` /
// `max_value` bound the range for normalisation.
struct DScalarField
{
    re_std::uint32_t     width     = 0;
    re_std::uint32_t     height    = 0;
    std::vector<DScalar> values;
    DScalar              min_value = 0.0;
    DScalar              max_value = 1.0;
};

// DAxisDecoration
//   struct: the rendered label, line, and tick marks for one axis, positioned
// in render space.
struct DAxisDecoration
{
    std::size_t              axis_index = 0;
    std::string              label;
    std::vector<DScalar>     tick_positions;
    std::vector<std::string> tick_labels;
};

// DScene
//   struct: the shared intermediate representation a lens produces and a
// renderer consumes — the complete, render-space description of one frame.
// `dimensions` is 1, 2, or 3; `bounds` is the axis-aligned extent of the
// rendered volume.
struct DScene
{
    re_std::uint32_t             dimensions = 3;
    std::vector<DRenderCell>     cells;
    DRenderPath                  path;
    DMaybe<DScalarField>          field;
    std::vector<DAxisDecoration> axes;
    DAabb3<DScalar>              bounds     = DAabb3<DScalar>::empty();
};

NS_END  // ui
NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_TOOLS_UI_SCENE_HPP
