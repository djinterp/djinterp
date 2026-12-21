/*******************************************************************************
* djinterp [tools]                                                      draw.hpp
*
*   The framework-agnostic 2D draw layer.  project_scene() takes a scene and a
* camera and flattens the 3D content into a depth-ordered list of 2D line
* segments in screen space: each cell becomes a wireframe cube, and the optimum
* path becomes a heat-coloured polyline drawn on top.  No windowing or drawing
* backend is involved - any 2D backend (an immediate-mode GUI, an SVG writer,
* a raster canvas) renders the same DDrawList.  Cells are depth-sorted back to
* front so translucency composites correctly under a painter's algorithm.
*   For a scene's scalar field, project_field() lays out the coloured grid,
* and layout_field() the whole labelled panel - captions, tick labels thinned
* to fit, and an overlay of marked cells and a trail through them - given the
* backend's text metrics. pick_field() and field_cell_rect() map between panel
* points and field cells, so every backend hit-tests the same way.
*
* HOW TO USE
* ----------
*   For a scene's cells, project_scene(scene, camera, viewport, config, hover,
* selected) gives a DDrawList: filled rects and translucent quads under stroked
* segments, then labels, each kind in the order to paint it, back to front.
* pick_cell(scene, camera, viewport, point) is the cell under a screen point, or
* no_cell.
*   For a scene's field, layout_field(scene, canvas, scale, style, text,
* overlay) lays out the whole labelled panel. project_field draws the grid
* alone; pick_field is the cell under a point, and field_cell_rect a cell's
* rectangle, in the same coordinates. Any 2D backend paints a DDrawList: an
* immediate-mode window, svg.hpp's writer, a raster.
*
* OPTIONS
* -------
*   project_scene reads the config's colours, filling and interaction, and takes
* the cells to show hovered and selected. DFieldScale: the colormap and the
* value range [low, high]; scale_of gives the field's own. DFieldStyle: the
* backdrop, text, grid and highlight colours, whether the range and the axis
* titles show, the tooltip, and the padding. DTextMetrics: the backend's line
* height and string width; without a width, text is measured as a monospace font
* half as wide as a line is tall. DFieldOverlay: the cells marked, outlined or
* filled, and a trail through cell centres.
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
* path:      /inc/djinterp/tools/ui/draw.hpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.06.18
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_TOOLS_UI_DRAW_HPP
#define DJINTERP_TOOLS_UI_DRAW_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (README
// rule 5); its module's floor is C++11, but math/geometry/geometry_common.hpp,
// which it reaches, needs C++17. The owner's ruling: compile at every level
// first; port down only where something needs it.
#include "../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <algorithm>   // std::sort, std::max, std::min
#include <cmath>       // std::ceil, std::floor
#include <cstddef>     // std::size_t
#include <cstdio>      // std::snprintf
#include <functional>  // std::function
#include <limits>      // std::numeric_limits
#include <string>      // std::string
#include <utility>     // std::move
#include <vector>      // std::vector
// djinterp
#include "../../modules/render/cpp/box.hpp"  // render3d::project_box,
                                             // box_edges, box_faces
// re_std
#include "../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint32_t
// djinterp [ui]
#include "./colormap.hpp"  // DColormap
#include "./config.hpp"    // DConfig
#include "./scene.hpp"     // DScene, DRenderCell, DScalarField
#include "./types.hpp"     // DScalar, DVec, DRgba, DCamera, DViewport, DRay


NS_DJINTERP
NS_UI

// DDrawSegment
//   struct: one stroked screen-space line segment with a colour, a stroke
// thickness, and a depth key (larger is farther) used for back-to-front
// ordering.
struct DDrawSegment
{
    DVec<2, DScalar> a;
    DVec<2, DScalar> b;
    DRgba            color;
    DScalar          thickness = 1.0;
    DScalar          depth     = 0.0;
};

// DDrawRect
//   struct: one filled, axis-aligned screen-space rectangle with a colour.
// Used for solid fills such as a scalar-field image cell.
struct DDrawRect
{
    DVec<2, DScalar> min;
    DVec<2, DScalar> max;
    DRgba            color;
};

// DDrawQuad
//   struct: one filled, four-cornered screen-space polygon with a colour and a
// depth key (larger is farther), used to paint translucent shape faces back to
// front.  Corners are given in perimeter order.
struct DDrawQuad
{
    DVec<2, DScalar> a;
    DVec<2, DScalar> b;
    DVec<2, DScalar> c;
    DVec<2, DScalar> d;
    DRgba            color;
    DScalar          depth = 0.0;
};

// DDrawLabel
//   struct: one screen-space text label with a colour.  The agnostic layer
// only positions it - `position` is the top-left of the text - and the
// frontend renders the glyphs.
struct DDrawLabel
{
    DVec<2, DScalar> position;
    std::string      text;
    DRgba            color;
};

// DDrawList
//   struct: the flattened 2D content of a scene, ready for any 2D backend:
// filled `rects` (backdrop) and `quads` (translucent faces, back to front)
// underneath stroked `segments`, with `labels` (text) drawn last on top.
struct DDrawList
{
    std::vector<DDrawRect>    rects;
    std::vector<DDrawQuad>    quads;
    std::vector<DDrawSegment> segments;
    std::vector<DDrawLabel>   labels;
};

// no_cell
//   sentinel: the absence of a cell, for picking and highlight queries.
constexpr std::size_t no_cell = static_cast<std::size_t>(-1);

NS_INTERNAL

    /**
     * @brief Projects a world point to the screen.
     *
     * @param[in] _camera    the camera.
     * @param[in] _viewport  the viewport.
     * @param[in] _world     the point.
     * @return x and y in pixels, z the depth key.
     */
    inline
    DVec<3, DScalar>
    project_point(
        const DCamera<DScalar>&   _camera,
        const DViewport<DScalar>& _viewport,
        const DVec<3, DScalar>&   _world
    )
    {
        return _camera.project(_world,
                               _viewport);
    }

    /**
     * @brief Mixes the colour midway between two path vertices', for the
     *        segment between them.
     *
     * @param[in] _a  one colour.
     * @param[in] _b  the other.
     * @return the colour.
     */
    D_NODISCARD inline
    DRgba
    average_color(
        const DRgba& _a,
        const DRgba& _b
    )
    {
        return lerp(_a,
                    _b,
                    static_cast<channel_t>(0.5));
    }

    /**
     * @brief Draws a decoration's line between two world points, projected, in
     *        the gridlines' colour and thickness, at depth 0.
     *
     * @param[in,out] _out       the list drawn into.
     * @param[in]     _camera    the camera.
     * @param[in]     _viewport  the viewport.
     * @param[in]     _from      one end.
     * @param[in]     _to        the other.
     * @param[in]     _config    the configuration.
     */
    inline
    void
    push_line(
        DDrawList&                _out,
        const DCamera<DScalar>&   _camera,
        const DViewport<DScalar>& _viewport,
        const DVec<3, DScalar>&   _from,
        const DVec<3, DScalar>&   _to,
        const DConfig&            _config
    )
    {
        DVec<3, DScalar> s0 = project_point(_camera,
                                            _viewport,
                                            _from);
        DVec<3, DScalar> s1 = project_point(_camera,
                                            _viewport,
                                            _to);

        DDrawSegment seg;
        seg.a         = DVec<2, DScalar>(s0[0],
                                         s0[1]);
        seg.b         = DVec<2, DScalar>(s1[0],
                                         s1[1]);
        seg.color     = _config.gridlines.color;
        seg.thickness = _config.gridlines.thickness;
        seg.depth     = static_cast<DScalar>(0);
        _out.segments.push_back(seg);

        return;
    }

    /**
     * @brief Draws a decoration's text at a world point, projected.
     *
     * @param[in,out] _out       the list drawn into.
     * @param[in]     _camera    the camera.
     * @param[in]     _viewport  the viewport.
     * @param[in]     _at        the point.
     * @param[in]     _text      the text.
     * @param[in]     _color     its colour.
     */
    inline
    void
    push_label(
        DDrawList&                _out,
        const DCamera<DScalar>&   _camera,
        const DViewport<DScalar>& _viewport,
        const DVec<3, DScalar>&   _at,
        const std::string&        _text,
        const DRgba&              _color
    )
    {
        DVec<3, DScalar> sl = project_point(_camera,
                                            _viewport,
                                            _at);

        DDrawLabel lab;
        lab.position = DVec<2, DScalar>(sl[0],
                                        sl[1]);
        lab.text     = _text;
        lab.color    = _color;
        _out.labels.push_back(static_cast<DDrawLabel&&>(lab));

        return;
    }

    /**
     * @brief Widens an axis line's ends to reach its ticks: a tick past the
     *        bounds takes the line with it.
     *
     * @param[in]     _dec   the axis's decoration.
     * @param[in,out] _from  the line's start.
     * @param[in,out] _to    its end.
     */
    inline
    void
    reach_ticks(
        const DAxisDecoration& _dec,
        DScalar&               _from,
        DScalar&               _to
    )
    {
        // no ticks
        if (_dec.tick_positions.empty())
        {
            return;
        }

        // the first tick before the line's start
        if (_dec.tick_positions.front() < _from)
        {
            _from = _dec.tick_positions.front();
        }

        // the last tick past the line's end
        if (_dec.tick_positions.back() > _to)
        {
            _to = _dec.tick_positions.back();
        }

        return;
    }

    /**
     * @brief Draws one axis's decoration: a line along it at the minimum of the
     *        others, reaching any tick past the bounds; tick marks with scale
     *        labels; and its name just past its far end.
     *
     * @note Ticks are 2% of the bounds' diagonal long.
     *
     * @param[in,out] _out       the list drawn into.
     * @param[in]     _camera    the camera.
     * @param[in]     _viewport  the viewport.
     * @param[in]     _config    the configuration.
     * @param[in]     _dec       the axis's decoration.
     * @param[in]     _lo        the bounds' minimum.
     * @param[in]     _hi        their maximum.
     */
    inline
    void
    append_axis(
        DDrawList&                _out,
        const DCamera<DScalar>&   _camera,
        const DViewport<DScalar>& _viewport,
        const DConfig&            _config,
        const DAxisDecoration&    _dec,
        const DVec<3, DScalar>&   _lo,
        const DVec<3, DScalar>&   _hi
    )
    {
        const std::size_t d = _dec.axis_index;

        const DScalar tick = (_hi - _lo).length() * static_cast<DScalar>(0.02);

        DRgba label_color = DRgba(_config.gridlines.color.to_rgb(),
                                  static_cast<channel_t>(1));

        // the dimension the ticks extend along
        const std::size_t perp = (d + 1) % 3;

        // the axis runs along dimension d, at the minimum of the others
        DScalar a0 = _lo[d];
        DScalar a1 = _hi[d];

        reach_ticks(_dec,
                    a0,
                    a1);

        // axis line
        if (_config.axes.show_lines)
        {
            DVec<3, DScalar> p0 = _lo;
            DVec<3, DScalar> p1 = _lo;

            p0[d] = a0;
            p1[d] = a1;

            push_line(_out,
                      _camera,
                      _viewport,
                      p0,
                      p1,
                      _config);
        }

        // tick marks + scale labels
        if (_config.axes.show_scales)
        {
            // a tick mark at each position
            for (std::size_t i = 0; i < _dec.tick_positions.size(); ++i)
            {
                DVec<3, DScalar> t0 = _lo;

                t0[d] = _dec.tick_positions[i];

                DVec<3, DScalar> t1 = t0;

                t1[perp] = _lo[perp] - tick;

                push_line(_out,
                          _camera,
                          _viewport,
                          t0,
                          t1,
                          _config);

                // the tick's label, where it has one
                if (i < _dec.tick_labels.size())
                {
                    // text just beyond the tick mark
                    DVec<3, DScalar> lp = t0;
                    lp[perp] = _lo[perp] - tick * static_cast<DScalar>(2);

                    push_label(_out,
                               _camera,
                               _viewport,
                               lp,
                               _dec.tick_labels[i],
                               label_color);
                }
            }
        }

        // axis name, past the far end so it clears the last tick
        if ( (_config.axes.show_labels) &&
             (!_dec.label.empty()) )
        {
            DVec<3, DScalar> lp = _lo;
            lp[d]    = a1 + tick * static_cast<DScalar>(3);
            lp[perp] = _lo[perp];

            push_label(_out,
                       _camera,
                       _viewport,
                       lp,
                       _dec.label,
                       label_color);
        }

        return;
    }

    /**
     * @brief Draws the scene's axis decorations, each of the three spatial
     *        axes' through append_axis, placed by the scene's bounds.
     *
     * @note Straight axes assume the Cartesian layout; under another mapper the
     *       cells curve and these do not.
     *
     * @param[in,out] _out       the list drawn into.
     * @param[in]     _scene     the scene.
     * @param[in]     _camera    the camera.
     * @param[in]     _viewport  the viewport.
     * @param[in]     _config    the configuration.
     */
    inline
    void
    append_axes(
        DDrawList&                _out,
        const DScene&             _scene,
        const DCamera<DScalar>&   _camera,
        const DViewport<DScalar>& _viewport,
        const DConfig&            _config
    )
    {
        // no decorations, or nothing to place them by
        if ( (_scene.axes.empty()) ||
             (_scene.bounds.is_empty()) )
        {
            return;
        }

        const DVec<3, DScalar> lo =
            DVec<3, DScalar>::from_array(_scene.bounds.m_min);
        const DVec<3, DScalar> hi =
            DVec<3, DScalar>::from_array(_scene.bounds.m_max);

        // each decorated axis
        for (const DAxisDecoration& dec : _scene.axes)
        {
            // only the three spatial axes are drawn
            if (dec.axis_index > 2)
            {
                continue;
            }

            append_axis(_out,
                        _camera,
                        _viewport,
                        _config,
                        dec,
                        lo,
                        hi);
        }

        return;
    }

    /**
     * @brief Says the colour a cell draws in.
     *
     * @note An unmarked cell fades with its distance behind the focal point,
     *       over the gridlines' fade_distance in world units (0 for no fade).
     *
     * @param[in] _cell      the cell.
     * @param[in] _index     its index.
     * @param[in] _eye       the camera's eye, worked out once for a scene.
     * @param[in] _camera    the camera.
     * @param[in] _config    the configuration.
     * @param[in] _hover     the cell hovered's index.
     * @param[in] _selected  the cell selected's index.
     * @return the colour: a selection, which lasts, outranks hover and a lens's
     *         highlight, which do not, and both outrank the cell's own colour.
     */
    D_NODISCARD inline
    DRgba
    cell_color(
        const DRenderCell&      _cell,
        std::size_t             _index,
        const DVec<3, DScalar>& _eye,
        const DCamera<DScalar>& _camera,
        const DConfig&          _config,
        std::size_t             _hover,
        std::size_t             _selected
    )
    {
        const DScalar fade_span = _config.gridlines.fade_distance;
        DRgba         color     = _cell.color;

        // a transient mark: hover or a lens's highlight
        if ( (_cell.highlighted) ||
             (_index == _hover) )
        {
            color = _config.interaction.highlight_color;
        }

        // the selection, which outranks it
        if (_index == _selected)
        {
            color = _config.interaction.selection_color;
        }

        const bool marked = ( (_cell.highlighted)  ||
                              (_index == _hover)   ||
                              (_index == _selected) );

        // unmarked, and a fade asked for: fade with distance behind the focal
        // point
        if ( (fade_span > static_cast<DScalar>(0)) &&
             (!marked) )
        {
            const DScalar dist = (_cell.position - _eye).length();

            DScalar fade = static_cast<DScalar>(1) -
                          (dist - _camera.m_distance) / fade_span;

            fade = (fade < static_cast<DScalar>(0)) ? static_cast<DScalar>(0)
                 : (fade > static_cast<DScalar>(1)) ? static_cast<DScalar>(1)
                 :                                   fade;

            color.a = static_cast<channel_t>(color.a * fade);
        }

        return color;
    }

    /**
     * @brief Draws one cell as a wireframe cube in its colour: its twelve edges
     *        as segments, and its six translucent faces as quads where the
     *        shape is filled.
     *
     * @note Each carries its own depth, for the sort project_scene does over
     *       every cell.
     *
     * @param[in,out] _segments  the segments drawn into.
     * @param[in,out] _quads     the quads drawn into.
     * @param[in]     _cell      the cell.
     * @param[in]     _color     its colour.
     * @param[in]     _camera    the camera.
     * @param[in]     _viewport  the viewport.
     * @param[in]     _config    the configuration.
     */
    inline
    void
    append_cell(
        std::vector<DDrawSegment>& _segments,
        std::vector<DDrawQuad>&    _quads,
        const DRenderCell&         _cell,
        DRgba                      _color,
        const DCamera<DScalar>&    _camera,
        const DViewport<DScalar>&  _viewport,
        const DConfig&             _config
    )
    {
        const DScalar half = _cell.size * static_cast<DScalar>(0.5);

        // the eight projected corners (and their depths) and the cell's centre
        const render3d::projected_box<DScalar> box =
            render3d::project_box(_camera,
                                  _viewport,
                                  _cell.position,
                                  DVec<3, DScalar>(half,
                                                   half,
                                                   half));

        DVec<2, DScalar> corner[8];

        // the cube's corners on the screen
        for (std::size_t i = 0; i < 8; ++i)
        {
            corner[i] = DVec<2, DScalar>(box.m_corners[i][0],
                                         box.m_corners[i][1]);
        }

        // a filled shape: the faces too
        if (_config.shape.filled)
        {
            // each face, as a translucent quad
            for (std::size_t f = 0; f < render3d::box_faces.size(); ++f)
            {
                const auto& face = render3d::box_faces[f];

                DDrawQuad q;
                q.a     = corner[face[0]];
                q.b     = corner[face[1]];
                q.c     = corner[face[2]];
                q.d     = corner[face[3]];
                q.color = _color;
                q.depth = render3d::face_depth(box,
                                               f);
                _quads.push_back(q);
            }
        }

        // each edge, as a segment
        for (const auto& edge : render3d::box_edges)
        {
            DDrawSegment seg;
            seg.a         = corner[edge[0]];
            seg.b         = corner[edge[1]];
            seg.color     = _color;
            seg.thickness = _config.gridlines.thickness;
            seg.depth     = box.m_center[2];
            _segments.push_back(seg);
        }

        return;
    }

    /**
     * @brief Draws the scene's path, one segment for each pair of nodes in
     *        their colours' average, in front of everything already drawn.
     *
     * @param[in,out] _out       the list drawn into.
     * @param[in]     _path      the path; one of fewer than two nodes draws
     *                           nothing.
     * @param[in]     _camera    the camera.
     * @param[in]     _viewport  the viewport.
     */
    inline
    void
    append_path(
        DDrawList&                _out,
        const DRenderPath&        _path,
        const DCamera<DScalar>&   _camera,
        const DViewport<DScalar>& _viewport
    )
    {
        // fewer than two nodes: no segment
        if (_path.nodes.size() < 2)
        {
            return;
        }

        std::vector<DVec<2, DScalar>> screen(_path.nodes.size());

        // each node, on the screen
        for (std::size_t i = 0; i < _path.nodes.size(); ++i)
        {
            DVec<3, DScalar> s = project_point(_camera,
                                               _viewport,
                                               _path.nodes[i].position);
            screen[i] = DVec<2, DScalar>(s[0],
                                         s[1]);
        }

        const DScalar front = -std::numeric_limits<DScalar>::infinity();

        // a segment between each pair of nodes
        for (std::size_t i = 0; (i + 1) < _path.nodes.size(); ++i)
        {
            DDrawSegment seg;
            seg.a         = screen[i];
            seg.b         = screen[i + 1];
            seg.color     = average_color(_path.nodes[i].color,
                                          _path.nodes[i + 1].color);
            seg.thickness = _path.thickness;
            seg.depth     = front;
            _out.segments.push_back(seg);
        }

        return;
    }

NS_END  // internal

/**
 * @brief Flattens a scene into a depth-ordered draw list.
 *
 * @param[in] _scene     the scene.
 * @param[in] _camera    the camera.
 * @param[in] _viewport  the pixel dimensions drawn into.
 * @param[in] _config    the visualization's settings.
 * @param[in] _hover     the cell under the pointer, or no_cell.
 * @param[in] _selected  the selected cell, or no_cell.
 * @return the draw list: the cells as wireframe cubes, back to front, then the
 *         path, so it draws over them.
 */
D_NODISCARD inline
DDrawList
project_scene(
    const DScene&             _scene,
    const DCamera<DScalar>&   _camera,
    const DViewport<DScalar>& _viewport,
    const DConfig&            _config,
    std::size_t               _hover = no_cell,
    std::size_t               _selected = no_cell
)
{
    const DVec<3, DScalar>    eye = _camera.eye();
    std::vector<DDrawSegment> cell_segments;
    std::vector<DDrawQuad>    face_quads;

    // each cell, coloured, as a cube
    for (std::size_t c = 0; c < _scene.cells.size(); ++c)
    {
        const DRenderCell& cell  = _scene.cells[c];
        const DRgba        color = internal::cell_color(cell,
                                                        c,
                                                        eye,
                                                        _camera,
                                                        _config,
                                                        _hover,
                                                        _selected);

        internal::append_cell(cell_segments,
                              face_quads,
                              cell,
                              color,
                              _camera,
                              _viewport,
                              _config);
    }

    // back to front (larger depth first)
    std::sort(cell_segments.begin(),
              cell_segments.end(),
              [](const DDrawSegment& _x, const DDrawSegment& _y) -> bool
              {
                  return _x.depth > _y.depth;
              });

    std::sort(face_quads.begin(),
              face_quads.end(),
              [](const DDrawQuad& _x, const DDrawQuad& _y) -> bool
              {
                  return _x.depth > _y.depth;
              });

    DDrawList out;

    // translucent faces, behind everything else
    out.quads = static_cast<std::vector<DDrawQuad>&&>(face_quads);

    // reference axes, behind the data
    if ( (_config.axes.show_lines)   ||
         (_config.axes.show_scales)  ||
         (_config.axes.show_labels) )
    {
        internal::append_axes(out,
                              _scene,
                              _camera,
                              _viewport,
                              _config);
    }

    // the cells, back to front, over the axes
    out.segments.insert(out.segments.end(),
                        cell_segments.begin(),
                        cell_segments.end());

    // the path, drawn on top of every cell
    internal::append_path(out,
                          _scene.path,
                          _camera,
                          _viewport);

    return out;
}

/**
 * @brief The cell a screen point picks.
 *
 * @param[in] _scene     the scene.
 * @param[in] _camera    the camera.
 * @param[in] _viewport  the pixel dimensions drawn into.
 * @param[in] _screen    the point, in pixels.
 * @return the index of the nearest cell whose box the pick ray through the
 *         point enters, or no_cell when the ray misses every cell. A cell's box
 *         is its rendered cube's, so the pick matches what the viewer sees.
 */
D_NODISCARD inline
std::size_t
pick_cell(
    const DScene&             _scene,
    const DCamera<DScalar>&   _camera,
    const DViewport<DScalar>& _viewport,
    const DVec<2, DScalar>&   _screen
)
{
    const DRay<DScalar> r = _camera.pick_ray(_screen[0],
                                             _screen[1],
                                             _viewport);

    std::size_t best   = no_cell;
    DScalar     best_t = std::numeric_limits<DScalar>::infinity();

    // each cell's box, against the pick ray
    for (std::size_t c = 0; c < _scene.cells.size(); ++c)
    {
        const DRenderCell& cell = _scene.cells[c];
        const DScalar      half = cell.size * static_cast<DScalar>(0.5);

        DVec<3, DScalar> lo(cell.position[0] - half,
                            cell.position[1] - half,
                            cell.position[2] - half);
        DVec<3, DScalar> hi(cell.position[0] + half,
                            cell.position[1] + half,
                            cell.position[2] + half);

        DScalar tn = static_cast<DScalar>(0);
        DScalar tf = static_cast<DScalar>(0);

        // the ray enters the box
        if (math::intersect_aabb(r,
                                 to_point(lo),
                                 to_point(hi),
                                 tn,
                                 tf))
        {
            // nearest forward entry (or exit, if the origin is inside the box)
            const DScalar t = (tn >= static_cast<DScalar>(0)) ? tn : tf;

            // nearer than the best so far
            if ( (t >= static_cast<DScalar>(0)) &&
                 (t < best_t) )
            {
                best_t = t;
                best   = c;
            }
        }
    }

    return best;
}

// DFieldScale
//   struct: how a scalar field's values become colours - the colormap, and
// the value range [low, high] it spans. Values outside the range take the
// colormap's end colours. Two fields drawn with one scale compare directly.
struct DFieldScale
{
    ui::DColormap colors = ui::DColormap::cool_warm();

    DScalar low  = 0.0;
    DScalar high = 1.0;
};

/**
 * @brief Makes a field's own range a scale, coloured by a colormap.
 *
 * @param[in] _field   the field.
 * @param[in] _colors  the colormap.
 * @return the scale.
 */
D_NODISCARD inline
DFieldScale
scale_of(
    const DScalarField& _field,
    ui::DColormap       _colors = ui::DColormap::cool_warm()
)
{
    DFieldScale out;
    out.colors = std::move(_colors);
    out.low    = _field.min_value;
    out.high   = _field.max_value;

    return out;
}

// DFieldCell
//   struct: one cell of a DScalarField, by column (the first display axis)
// and row (the second).
struct DFieldCell
{
    re_std::uint32_t col = 0;
    re_std::uint32_t row = 0;
};

/**
 * @brief Lays a scalar field out as a grid of coloured rectangles filling the
 *        panel [0, _size], one cell to a sample, coloured by a scale.
 *
 * @note Rows are flipped, so the field's second axis increases upward, as a
 *       plot's does; the caller offsets the result by the panel's origin, as
 *       render_draw_list does.
 *
 * @param[in] _field  the field.
 * @param[in] _size   the panel's size.
 * @param[in] _scale  the scale.
 * @return the rectangles; an absent sample (NaN) is left out, so the backdrop
 *         shows through.
 */
D_NODISCARD inline
DDrawList
project_field(
    const DScalarField&     _field,
    const DVec<2, DScalar>& _size,
    const DFieldScale&      _scale
)
{
    DDrawList out;

    // an empty field: nothing to lay out
    if ( (_field.width == 0) ||
         (_field.height == 0) )
    {
        return out;
    }

    const DScalar span = _scale.high - _scale.low;
    const DScalar cw   = _size[0] / static_cast<DScalar>(_field.width);
    const DScalar ch   = _size[1] / static_cast<DScalar>(_field.height);

    out.rects.reserve(static_cast<std::size_t>(_field.width) * _field.height);

    // each row of the field
    for (re_std::uint32_t row = 0; row < _field.height; ++row)
    {
        // flip vertically: field row 0 sits at the bottom of the panel
        const re_std::uint32_t srow = _field.height - 1u - row;

        // each sample of the row
        for (re_std::uint32_t col = 0; col < _field.width; ++col)
        {
            const DScalar v = _field.values[row * _field.width + col];

            // NaN marks an absent sample
            if (v != v)
            {
                continue;
            }

            const DScalar t = (span > static_cast<DScalar>(0))
                                 ? (v - _scale.low) / span
                                 : static_cast<DScalar>(0.5);

            DDrawRect r;
            r.min   = DVec<2, DScalar>(static_cast<DScalar>(col)      * cw,
                                       static_cast<DScalar>(srow)     * ch);
            r.max   = DVec<2, DScalar>(static_cast<DScalar>(col  + 1) * cw,
                                       static_cast<DScalar>(srow + 1) * ch);
            r.color = _scale.colors.sample(t,
                                           static_cast<DScalar>(1));
            out.rects.push_back(r);
        }
    }

    return out;
}

/**
 * @brief Lays a scalar field out as project_field does, coloured cool to warm
 *        over the field's own range.
 *
 * @param[in] _field  the field.
 * @param[in] _size   the panel's size.
 * @return the rectangles.
 */
D_NODISCARD inline
DDrawList
project_field(
    const DScalarField&     _field,
    const DVec<2, DScalar>& _size
)
{
    return project_field(_field,
                         _size,
                         scale_of(_field));
}

/**
 * @brief The field's cell under a point.
 *
 * @param[in] _field  the field.
 * @param[in] _size   the panel's size, as project_field takes it.
 * @param[in] _point  the point, in the panel's coordinates.
 * @return the cell, or nothing when the point is outside the panel.
 */
D_NODISCARD inline
DMaybe<DFieldCell>
pick_field(
    const DScalarField&     _field,
    const DVec<2, DScalar>& _size,
    const DVec<2, DScalar>& _point
)
{
    // an empty field, or a point outside the panel
    if ( (_field.width == 0)                    ||
         (_field.height == 0)                   ||
         (_point[0] < static_cast<DScalar>(0))  ||
         (_point[1] < static_cast<DScalar>(0))  ||
         (_point[0] >= _size[0])                ||
         (_point[1] >= _size[1]) )
    {
        return nothing<DFieldCell>();
    }

    const DScalar cw = _size[0] / static_cast<DScalar>(_field.width);
    const DScalar ch = _size[1] / static_cast<DScalar>(_field.height);

    const DScalar          at_x = std::floor(_point[0] / cw);
    const DScalar          at_y = std::floor(_point[1] / ch);
    const re_std::uint32_t col  = std::min(_field.width - 1u,
                                           static_cast<re_std::uint32_t>(at_x));
    const re_std::uint32_t srow = std::min(_field.height - 1u,
                                           static_cast<re_std::uint32_t>(at_y));

    DFieldCell out;
    out.col = col;
    out.row = _field.height - 1u - srow;

    return just(out);
}

/**
 * @brief Says the rectangle project_field gives a cell, in the same
 *        coordinates.
 *
 * @param[in] _field  the field.
 * @param[in] _size   the panel's size.
 * @param[in] _cell   the cell.
 * @return the rectangle, its colour left transparent for the caller to set.
 */
D_NODISCARD inline
DDrawRect
field_cell_rect(
    const DScalarField&     _field,
    const DVec<2, DScalar>& _size,
    const DFieldCell&       _cell
)
{
    DDrawRect out;
    out.color = DRgba(0.0f,
                      0.0f,
                      0.0f,
                      0.0f);

    // an empty field: no rectangle
    if ( (_field.width == 0) ||
         (_field.height == 0) )
    {
        return out;
    }

    const DScalar          cw = _size[0] / static_cast<DScalar>(_field.width);
    const DScalar          ch = _size[1] / static_cast<DScalar>(_field.height);
    const re_std::uint32_t srow = _field.height - 1u - _cell.row;

    out.min = DVec<2, DScalar>(static_cast<DScalar>(_cell.col) * cw,
                               static_cast<DScalar>(srow) * ch);
    out.max = DVec<2, DScalar>(static_cast<DScalar>(_cell.col + 1u) * cw,
                               static_cast<DScalar>(srow + 1u) * ch);

    return out;
}

// DTextMetrics
//   struct: what a layout needs to know about the backend's text - the
// height of a line and the width of a string. Without a width function, text
// is measured as a monospace font half as wide as a line is tall.
struct DTextMetrics
{
    DScalar                                    line_height = 14.0;
    std::function<DScalar(const std::string&)> width;

    /**
     * @brief Measures a text's width.
     *
     * @param[in] _text  the text.
     * @return the width: the width function's, or a monospace font's half as
     *         wide as a line is tall.
     */
    D_NODISCARD
    DScalar measure(
        const std::string& _text
    ) const
    {
        return width ? width(_text)
                     : (line_height * static_cast<DScalar>(0.5) *
                        static_cast<DScalar>(_text.size()));
    }
};

// DFieldStyle
//   struct: the look of a labelled field panel. `grid` draws hairlines
// between cells when opaque enough to see; `highlight` and `tooltip` are for
// interactive frontends (the hovered cell).
struct DFieldStyle
{
    DRgba   backdrop    = DRgba(0.078f,
                                0.086f,
                                0.110f,
                                1.0f);
    DRgba   text        = DRgba(0.824f,
                                0.839f,
                                0.871f,
                                1.0f);
    DRgba   grid        = DRgba(0.0f,
                                0.0f,
                                0.0f,
                                0.0f);
    DRgba   highlight   = DRgba(1.0f,
                                0.80f,
                                0.10f,
                                1.0f);
    bool    show_range  = true;
    bool    show_titles = true;
    bool    tooltip     = true;
    DScalar padding     = 4.0;
};

// DFieldMark
//   struct: a cell to call out - outlined, or filled when `filled` is set.
struct DFieldMark
{
    DFieldCell cell;
    DRgba      color;
    DScalar    thickness = 2.0;
    bool       filled    = false;
};

// DFieldOverlay
//   struct: what is drawn over a field - marked cells, and a trail: a
// polyline through the centres of its cells, in order.
struct DFieldOverlay
{
    std::vector<DFieldMark> marks;
    std::vector<DFieldCell> trail;
    DRgba                   trail_color     = DRgba(0.90f,
                                                    0.20f,
                                                    0.20f,
                                                    1.0f);
    DScalar                 trail_thickness = 2.0;
};

// DFieldLayout
//   struct: a laid-out field panel: where the grid went inside the canvas,
// and everything to draw, in canvas coordinates.
struct DFieldLayout
{
    DVec<2, DScalar> grid_min;
    DVec<2, DScalar> grid_size;
    DDrawList        list;
};

NS_INTERNAL

    /**
     * @brief Moves a rectangle by an offset.
     *
     * @param[in] _r   the rectangle.
     * @param[in] _by  the offset.
     * @return the rectangle moved.
     */
    D_NODISCARD inline
    DDrawRect
    offset_rect(
        DDrawRect               _r,
        const DVec<2, DScalar>& _by
    )
    {
        _r.min = _r.min + _by;
        _r.max = _r.max + _by;

        return _r;
    }

    /**
     * @brief Writes a value in six significant digits.
     *
     * @param[in] _value  the value.
     * @return the text.
     */
    D_NODISCARD
    inline
    std::string
    format_value(
        DScalar _value
    )
    {
        char text[32];  // filled before it is read
        std::snprintf(text,
                      sizeof(text),
                      "%.6g",
                      static_cast<double>(_value));

        return text;
    }

    /**
     * @brief Draws a rectangle's four sides, as segments.
     *
     * @param[in,out] _out        the list drawn into.
     * @param[in]     _r          the rectangle.
     * @param[in]     _color      their colour.
     * @param[in]     _thickness  their thickness.
     */
    inline
    void
    outline(
        DDrawList&       _out,
        const DDrawRect& _r,
        const DRgba&     _color,
        DScalar          _thickness
    )
    {
        const DVec<2, DScalar> corners[4] = {
            _r.min,
            DVec<2, DScalar>(_r.max[0],
                             _r.min[1]),
            _r.max,
            DVec<2, DScalar>(_r.min[0],
                             _r.max[1]) };

        // each side
        for (std::size_t i = 0; i < 4; ++i)
        {
            DDrawSegment seg;
            seg.a         = corners[i];
            seg.b         = corners[(i + 1) % 4];
            seg.color     = _color;
            seg.thickness = _thickness;
            _out.segments.push_back(seg);
        }

        return;
    }

    /**
     * @brief Draws one caption line of a field panel, at a height.
     *
     * @param[in,out] _out    the list drawn into.
     * @param[in]     _y      the height.
     * @param[in]     _text   the text.
     * @param[in]     _color  its colour.
     */
    inline
    void
    append_caption(
        DDrawList&         _out,
        DScalar            _y,
        const std::string& _text,
        const DRgba&       _color
    )
    {
        DDrawLabel lab;
        lab.position = DVec<2, DScalar>(0.0,
                                        _y);
        lab.text     = _text;
        lab.color    = _color;
        _out.labels.push_back(lab);

        return;
    }

    /**
     * @brief Draws a field panel's captions along its top: the value range and
     *        then the axes' names, as the style asks for them.
     *
     * @param[in,out] _out          the list drawn into.
     * @param[in]     _xd           the first axis's decoration; nullptr for
     *                              none.
     * @param[in]     _yd           the second's; nullptr for none.
     * @param[in]     _scale        the scale.
     * @param[in]     _style        the style.
     * @param[in]     _line_height  a line's height.
     * @return the height they take, with the padding below them; 0 when there
     *         are none.
     */
    D_NODISCARD inline
    DScalar
    append_captions(
        DDrawList&             _out,
        const DAxisDecoration* _xd,
        const DAxisDecoration* _yd,
        const DFieldScale&     _scale,
        const DFieldStyle&     _style,
        DScalar                _line_height
    )
    {
        DScalar top = 0.0;

        // the value range, when the style asks for it
        if (_style.show_range)
        {
            append_caption(_out,
                           top,
                           "range " + format_value(_scale.low) + " to " +
                               format_value(_scale.high),
                           _style.text);
            top += _line_height;
        }

        // the axes' names, when the style asks for them and there are any
        if ( (_style.show_titles) &&
             ( ( (_xd) &&
                 (!_xd->label.empty()) ) ||
               ( (_yd) &&
                 (!_yd->label.empty()) ) ) )
        {
            append_caption(_out,
                           top,
                           "x: " + (_xd ? _xd->label : std::string()) +
                               "    y: " +
                               (_yd ? _yd->label : std::string()),
                           _style.text);
            top += _line_height;
        }

        return (top > 0.0) ? (top + _style.padding) : top;
    }

    /**
     * @brief Measures the width of an axis's widest tick label.
     *
     * @param[in] _axis  the axis's decoration; nullptr for none.
     * @param[in] _text  the metrics.
     * @return the width; 0 for no axis.
     */
    D_NODISCARD inline
    DScalar
    widest_tick(
        const DAxisDecoration* _axis,
        const DTextMetrics&    _text
    )
    {
        DScalar widest = 0.0;

        // an axis to measure
        if (_axis)
        {
            // each tick label
            for (const std::string& t : _axis->tick_labels)
            {
                widest = std::max(widest,
                                  _text.measure(t));
            }
        }

        return widest;
    }

    /**
     * @brief Draws a field panel's grid at the layout's grid_min: its backdrop,
     *        its coloured cells, and hairlines between cells that are 4 or more
     *        wide.
     *
     * @param[in,out] _out          the layout drawn into.
     * @param[in]     _field        the field.
     * @param[in]     _scale        the scale.
     * @param[in]     _style        the style.
     * @param[in]     _cell_width   a cell's width.
     * @param[in]     _cell_height  a cell's height.
     */
    inline
    void
    append_field_grid(
        DFieldLayout&       _out,
        const DScalarField& _field,
        const DFieldScale&  _scale,
        const DFieldStyle&  _style,
        DScalar             _cell_width,
        DScalar             _cell_height
    )
    {
        // a backdrop, unless it is transparent
        if (_style.backdrop.a > 0.0f)
        {
            DDrawRect back;
            back.min   = _out.grid_min;
            back.max   = _out.grid_min + _out.grid_size;
            back.color = _style.backdrop;
            _out.list.rects.push_back(back);
        }

        // the coloured cells, moved to the grid
        for (const DDrawRect& r : project_field(_field,
                                                _out.grid_size,
                                                _scale).rects)
        {
            _out.list.rects.push_back(offset_rect(r,
                                                  _out.grid_min));
        }

        // hairlines only where cells are wide enough to separate
        if (!( (_style.grid.a > 0.0f)  &&
               (_cell_width >= 4.0)    &&
               (_cell_height >= 4.0) ))
        {
            return;
        }

        // a hairline between each pair of columns
        for (re_std::uint32_t i = 1; i < _field.width; ++i)
        {
            DDrawSegment seg;
            seg.a     = _out.grid_min + DVec<2, DScalar>(_cell_width * i,
                                                         0.0);
            seg.b     = _out.grid_min + DVec<2, DScalar>(_cell_width * i,
                                                         _out.grid_size[1]);
            seg.color = _style.grid;
            _out.list.segments.push_back(seg);
        }

        // a hairline between each pair of rows
        for (re_std::uint32_t j = 1; j < _field.height; ++j)
        {
            DDrawSegment seg;
            seg.a     = _out.grid_min + DVec<2, DScalar>(0.0,
                                                         _cell_height * j);
            seg.b     = _out.grid_min + DVec<2, DScalar>(_out.grid_size[0],
                                                         _cell_height * j);
            seg.color = _style.grid;
            _out.list.segments.push_back(seg);
        }

        return;
    }

    /**
     * @brief Draws the column labels under a field panel's grid, every n-th
     *        where they would collide.
     *
     * @param[in,out] _out         the layout drawn into.
     * @param[in]     _field       the field.
     * @param[in]     _xd          the first axis's decoration.
     * @param[in]     _widest      the widest label's width.
     * @param[in]     _style       the style.
     * @param[in]     _text        the metrics.
     * @param[in]     _cell_width  a cell's width.
     */
    inline
    void
    append_column_labels(
        DFieldLayout&          _out,
        const DScalarField&    _field,
        const DAxisDecoration& _xd,
        DScalar                _widest,
        const DFieldStyle&     _style,
        const DTextMetrics&    _text,
        DScalar                _cell_width
    )
    {
        const DScalar     pad  = _style.padding;
        const std::size_t step = std::max<std::size_t>(
            1, static_cast<std::size_t>(std::ceil((_widest + pad) /
                                                  _cell_width)));

        // every step-th column's label
        for (std::size_t i = 0;
             ( (i < _field.width) &&
               (i < _xd.tick_labels.size()) );
             i += step)
        {
            const std::string& t  = _xd.tick_labels[i];
            const DScalar      cx = _out.grid_min[0] +
                                    ((static_cast<DScalar>(i) + 0.5) *
                                     _cell_width);

            DDrawLabel lab;
            lab.position = DVec<2, DScalar>(cx - (_text.measure(t) * 0.5),
                                            _out.grid_min[1] +
                                              _out.grid_size[1] +
                                              (pad * 0.5));
            lab.text     = t;
            lab.color    = _style.text;
            _out.list.labels.push_back(lab);
        }

        return;
    }

    /**
     * @brief Draws the row labels left of a field panel's grid, ending at a
     *        left edge less the padding, every n-th where they would collide.
     *
     * @param[in,out] _out          the layout drawn into.
     * @param[in]     _field        the field.
     * @param[in]     _yd           the second axis's decoration.
     * @param[in]     _left         the left edge they end at.
     * @param[in]     _style        the style.
     * @param[in]     _text         the metrics.
     * @param[in]     _cell_height  a cell's height.
     */
    inline
    void
    append_row_labels(
        DFieldLayout&          _out,
        const DScalarField&    _field,
        const DAxisDecoration& _yd,
        DScalar                _left,
        const DFieldStyle&     _style,
        const DTextMetrics&    _text,
        DScalar                _cell_height
    )
    {
        const DScalar     lh   = _text.line_height;
        const std::size_t step = std::max<std::size_t>(
            1, static_cast<std::size_t>(std::ceil(lh / _cell_height)));

        // every step-th row's label
        for (std::size_t j = 0;
             ( (j < _field.height) &&
               (j < _yd.tick_labels.size()) );
             j += step)
        {
            const std::string& t  = _yd.tick_labels[j];
            const DScalar      cy =
                _out.grid_min[1] +
                ((static_cast<DScalar>(_field.height - 1u - j) + 0.5) *
                 _cell_height);

            DDrawLabel lab;
            lab.position = DVec<2, DScalar>(_left - _style.padding -
                                              _text.measure(t),
                                            cy - (lh * 0.5));
            lab.text     = t;
            lab.color    = _style.text;
            _out.list.labels.push_back(lab);
        }

        return;
    }

    /**
     * @brief Draws an overlay over a field panel's grid: its marks, filled or
     *        outlined, then its trail through the centres of the cells it
     *        names.
     *
     * @param[in,out] _out      the layout drawn into.
     * @param[in]     _field    the field.
     * @param[in]     _overlay  the overlay; a mark outside the field is left
     *                          out.
     */
    inline
    void
    append_field_overlay(
        DFieldLayout&        _out,
        const DScalarField&  _field,
        const DFieldOverlay& _overlay
    )
    {
        // each mark
        for (const DFieldMark& m : _overlay.marks)
        {
            // outside the field: left out
            if ( (m.cell.col >= _field.width) ||
                 (m.cell.row >= _field.height) )
            {
                continue;
            }

            DDrawRect r = offset_rect(field_cell_rect(_field,
                                                      _out.grid_size,
                                                      m.cell),
                                      _out.grid_min);

            // a filled mark, or an outlined one
            if (m.filled)
            {
                r.color = m.color;
                _out.list.rects.push_back(r);
            }
            else
            {
                outline(_out.list,
                        r,
                        m.color,
                        m.thickness);
            }
        }

        // the trail, a segment between each pair of cells
        for (std::size_t i = 1; i < _overlay.trail.size(); ++i)
        {
            const DFieldCell& a  = _overlay.trail[i - 1];
            const DFieldCell& b  = _overlay.trail[i];
            const DDrawRect   ra = field_cell_rect(_field,
                                                   _out.grid_size,
                                                   a);
            const DDrawRect   rb = field_cell_rect(_field,
                                                   _out.grid_size,
                                                   b);

            DDrawSegment seg;
            seg.a         = _out.grid_min + ((ra.min + ra.max) * 0.5);
            seg.b         = _out.grid_min + ((rb.min + rb.max) * 0.5);
            seg.color     = _overlay.trail_color;
            seg.thickness = _overlay.trail_thickness;
            _out.list.segments.push_back(seg);
        }

        return;
    }

NS_END  // internal

/**
 * @brief Lays a scene's scalar field out as a labelled panel filling the
 *        canvas: captions along the top, row labels to the left, column labels
 *        below, the coloured grid, and the overlay on top.
 *
 * @note Labels are thinned to every n-th where they would collide. The first
 *       and second axis decorations label the columns and the rows, as the
 *       heatmap lens makes them.
 *
 * @param[in] _scene    the scene.
 * @param[in] _canvas   the canvas's size.
 * @param[in] _scale    the scale.
 * @param[in] _style    the style.
 * @param[in] _text     the metrics.
 * @param[in] _overlay  the overlay.
 * @return the layout; a scene without a field lays out a one-line notice.
 */
D_NODISCARD inline
DFieldLayout
layout_field(
    const DScene&           _scene,
    const DVec<2, DScalar>& _canvas,
    const DFieldScale&      _scale,
    const DFieldStyle&      _style,
    const DTextMetrics&     _text,
    const DFieldOverlay&    _overlay = DFieldOverlay()
)
{
    DFieldLayout  out;
    const DScalar lh  = _text.line_height;
    const DScalar pad = _style.padding;

    // a scene without a field has nothing to lay out
    if (!_scene.field.has_value())
    {
        DDrawLabel notice;
        notice.position = DVec<2, DScalar>(0.0,
                                           0.0);
        notice.text     = "(this scene has no scalar field)";
        notice.color    = _style.text;
        out.list.labels.push_back(notice);

        return out;
    }

    const DScalarField&          field = _scene.field.value();
    const DAxisDecoration* const xd    = (_scene.axes.size() > 0)
                                            ? &_scene.axes[0]
                                            : nullptr;
    const DAxisDecoration* const yd    = (_scene.axes.size() > 1)
                                            ? &_scene.axes[1]
                                            : nullptr;

    // captions along the top, and margins for the tick labels
    const DScalar top      = internal::append_captions(out.list,
                                                       xd,
                                                       yd,
                                                       _scale,
                                                       _style,
                                                       lh);
    const DScalar widest_y = internal::widest_tick(yd,
                                                   _text);
    const DScalar widest_x = internal::widest_tick(xd,
                                                   _text);
    const DScalar left     = (widest_y > 0.0) ? (widest_y + (pad * 2.0))
                                              : 0.0;
    const DScalar bottom   = (widest_x > 0.0) ? (lh + pad) : 0.0;

    out.grid_min  = DVec<2, DScalar>(left,
                                     top);
    out.grid_size = DVec<2, DScalar>(std::max(1.0,
                                              _canvas[0] - left),
                                     std::max(1.0,
                                              _canvas[1] - top - bottom));

    const DScalar cw = out.grid_size[0] / static_cast<DScalar>(
                          std::max<re_std::uint32_t>(1u,
                                                     field.width));
    const DScalar ch = out.grid_size[1] / static_cast<DScalar>(
                          std::max<re_std::uint32_t>(1u,
                                                     field.height));

    // the grid, its labels, and the overlay over them
    internal::append_field_grid(out,
                                field,
                                _scale,
                                _style,
                                cw,
                                ch);

    // column labels, where there is a first axis
    if (xd)
    {
        internal::append_column_labels(out,
                                       field,
                                       *xd,
                                       widest_x,
                                       _style,
                                       _text,
                                       cw);
    }

    // row labels, where there is a second axis
    if (yd)
    {
        internal::append_row_labels(out,
                                    field,
                                    *yd,
                                    left,
                                    _style,
                                    _text,
                                    ch);
    }

    internal::append_field_overlay(out,
                                   field,
                                   _overlay);

    return out;
}

NS_END  // ui
NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_TOOLS_UI_DRAW_HPP
