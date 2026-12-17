/*******************************************************************************
* djinterp [tools]                                                    common.hpp
*
*   Shared building blocks for the concrete lenses, factored out so each lens
* expresses only what makes it distinct.  Covers display-axis resolution, the
* placement rule that maps axis coordinates into render space (and its
* normalised inverse), path projection, axis decorations, and the bridge that
* turns LOD cells (lod.hpp) into render cells.  Colour comes from the
* configuration's colormap (colormap.hpp).  All helpers live in the internal
* namespace.
*
* HOW TO USE
* ----------
*   Not for callers: the building blocks of a lens, in djinterp::ui::internal,
* as slice.hpp and heatmap.hpp use them. A new lens takes its display axes from
* resolve_display_axes, places coordinates with place, denormalize and
* normalize_coord, adds the path with build_path and each axis with
* make_decoration, and turns nested cells into render cells with
* build_lod_render_cells.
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
* path:      /inc/djinterp/tools/ui/lenses/common.hpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.06.18
*                                                            revised: 2026.12.15
*******************************************************************************/

#ifndef DJINTERP_TOOLS_UI_LENSES_COMMON_HPP
#define DJINTERP_TOOLS_UI_LENSES_COMMON_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (README
// rule 5); its module's floor is C++11, but math/geometry/geometry_common.hpp,
// which it reaches, needs C++17. The owner's ruling: compile at every level
// first; port down only where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>  // std::size_t
#include <string>   // std::string, std::to_string
#include <vector>   // std::vector
// djinterp [ui]
#include "../lens.hpp"               // DLensError, result, ok, err
#include "../state.hpp"              // DStateSource, DPath, DPathNode
#include "../config.hpp"             // DConfig
#include "../scene.hpp"              // DScene, DAxisDecoration, DRenderPathNode
#include "../colormap.hpp"           // DColormap::sample
#include "../coordinate_mapper.hpp"  // DCoordinateMapper
#include "../lod.hpp"                // DLodCell
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // fixed-width integers


NS_DJINTERP
NS_UI

NS_INTERNAL

    /**
     * @brief Picks the axes laid out in space.
     *
     * @param[in] _requested   the axes asked for; empty for none.
     * @param[in] _axis_count  how many axes the space has.
     * @param[in] _max_axes    the most laid out.
     * @return an explicit request's axes that are in range, each once, at most
     *         `_max_axes` of them; with no request, the space's first axes.
     */
    D_NODISCARD
    inline
    std::vector<std::size_t>
    resolve_display_axes(
        const std::vector<std::size_t>& _requested,
        std::size_t                     _axis_count,
        std::size_t                     _max_axes
    )
    {
        std::vector<std::size_t> out;

        // no request: the space's first axes
        if (_requested.empty())
        {
            const std::size_t take = (_axis_count < _max_axes)
                                         ? _axis_count
                                         : _max_axes;

            // each of them
            for (std::size_t i = 0; i < take; ++i)
            {
                out.push_back(i);
            }

            return out;
        }

        // each requested axis
        for (std::size_t i = 0; i < _requested.size(); ++i)
        {
            const std::size_t a = _requested[i];

            // out of range: left out
            if (a >= _axis_count)
            {
                continue;
            }

            bool seen = false;

            // already taken?
            for (std::size_t j = 0; j < out.size(); ++j)
            {
                // taken
                if (out[j] == a)
                {
                    seen = true;
                }
            }

            // new, and room for it
            if ( (!seen) &&
                 (out.size() < _max_axes) )
            {
                out.push_back(a);
            }
        }

        return out;
    }

    /**
     * @brief Finds the axes a lens lays out, for a frame it can build.
     *
     * @param[in] _state     the state space.
     * @param[in] _config    the visualization's settings; its lens.axes are
     *                       the axes asked for.
     * @param[in] _frame     the frame, from 0.
     * @param[in] _max_axes  how many axes the lens shows at most.
     * @return the axes, as resolve_display_axes gives them; or why there are
     *         none: the space has no axes, the frame is past its last, more
     *         axes are asked for than the lens shows, or none asked for is in
     *         range.
     */
    D_NODISCARD
    inline
    result<std::vector<std::size_t>, DLensError>
    checked_display_axes(
        const DStateSource& _state,
        const DConfig&      _config,
        std::size_t         _frame,
        std::size_t         _max_axes
    )
    {
        using DAxes = std::vector<std::size_t>;

        // no axes
        if (_state.axis_count() == 0)
        {
            return err<DAxes, DLensError>(DLensError::no_axes);
        }

        // no such frame
        if (_frame >= _state.frame_count())
        {
            return err<DAxes, DLensError>(DLensError::frame_out_of_range);
        }

        // more axes than the lens shows
        if (_config.lens.axes.size() > _max_axes)
        {
            return err<DAxes, DLensError>(DLensError::too_many_axes);
        }

        DAxes display = resolve_display_axes(_config.lens.axes,
                                             _state.axis_count(),
                                             _max_axes);

        // no axis to show
        if (display.empty())
        {
            return err<DAxes, DLensError>(DLensError::too_few_axes);
        }

        return ok<DAxes, DLensError>(static_cast<DAxes&&>(display));
    }

    /**
     * @brief Says how many cells lie along an axis.
     *
     * @param[in] _axis               the axis.
     * @param[in] _default_divisions  a continuous axis's sampling, where it
     *                                fixes none.
     * @return a discrete axis's states, or a continuous one's fixed sampling
     *         resolution.
     */
    D_NODISCARD
    inline
    std::size_t
    axis_divisions(
        const DAxis& _axis,
        std::size_t  _default_divisions
    )
    {
        // a discrete axis: one cell for each state, at least one
        if (_axis.kind == DAxisKind::discrete)
        {
            const std::size_t n = _axis.count();

            return (n == 0) ? 1 : n;
        }

        return _default_divisions;
    }

    /**
     * @brief Says the axis-space coordinate of a grid index.
     *
     * @param[in] _axis       the axis.
     * @param[in] _index      the index.
     * @param[in] _divisions  how many cells lie along it.
     * @return a discrete axis's index, or a continuous axis's [min, max]
     *         sampled evenly.
     */
    D_NODISCARD
    inline
    DScalar
    grid_value(
        const DAxis& _axis,
        std::size_t  _index,
        std::size_t  _divisions
    )
    {
        // a discrete axis: the index itself
        if (_axis.kind == DAxisKind::discrete)
        {
            return static_cast<DScalar>(_index);
        }

        // a single division: the axis's minimum
        if (_divisions <= 1)
        {
            return _axis.min;
        }

        const DScalar t = static_cast<DScalar>(_index) /
                         static_cast<DScalar>(_divisions - 1);

        return _axis.min + (_axis.max - _axis.min) * t;
    }

    /**
     * @brief Places an axis-space coordinate in render space along an axis.
     *
     * @note Grid cells and path vertices both go through it, which keeps them
     *       registered.
     *
     * @param[in] _axis     the axis.
     * @param[in] _value    the coordinate.
     * @param[in] _spacing  the spacing between a discrete axis's cells.
     * @return a discrete axis's spread by (1 + spacing), a continuous one's as
     *         it is.
     */
    D_NODISCARD
    inline
    DScalar
    place(
        const DAxis& _axis,
        DScalar      _value,
        DScalar      _spacing
    )
    {
        // a discrete axis: spread by the spacing
        if (_axis.kind == DAxisKind::discrete)
        {
            return _value * (static_cast<DScalar>(1) + _spacing);
        }

        return _value;
    }

    /**
     * @brief Places a normalised position along an axis in render space,
     *        matching the placed extent of the flat grid.
     *
     * @param[in] _axis     the axis.
     * @param[in] _p        the position, in [0, 1].
     * @param[in] _spacing  the spacing between a discrete axis's cells.
     * @return the render-space coordinate.
     */
    D_NODISCARD
    inline
    DScalar
    denormalize(
        const DAxis& _axis,
        DScalar      _p,
        DScalar      _spacing
    )
    {
        // a discrete axis: across its placed states
        if (_axis.kind == DAxisKind::discrete)
        {
            const std::size_t n = _axis.count();

            // one state or none: at 0
            if (n <= 1)
            {
                return static_cast<DScalar>(0);
            }

            return _p * static_cast<DScalar>(n - 1) *
                   (static_cast<DScalar>(1) + _spacing);
        }

        return _axis.min + _p * (_axis.max - _axis.min);
    }

    /**
     * @brief Normalises an axis-space coordinate: the inverse of the grid's
     *        sampling, which places a focus.
     *
     * @param[in] _axis   the axis.
     * @param[in] _coord  the coordinate.
     * @return the position, in [0, 1].
     */
    D_NODISCARD
    inline
    DScalar
    normalize_coord(
        const DAxis& _axis,
        DScalar      _coord
    )
    {
        DScalar p = static_cast<DScalar>(0);

        // a discrete axis: by its states
        if (_axis.kind == DAxisKind::discrete)
        {
            const std::size_t n = _axis.count();

            p = (n <= 1)
                    ? static_cast<DScalar>(0)
                    : _coord / static_cast<DScalar>(n - 1);
        }
        else
        {
            const DScalar span = _axis.max - _axis.min;

            p = (span == static_cast<DScalar>(0))
                    ? static_cast<DScalar>(0)
                    : (_coord - _axis.min) / span;
        }

        // below 0: held at 0
        if (p < static_cast<DScalar>(0))
        {
            p = static_cast<DScalar>(0);
        }

        // above 1: held at 1
        if (p > static_cast<DScalar>(1))
        {
            p = static_cast<DScalar>(1);
        }

        return p;
    }

    /**
     * @brief Writes a coordinate as plain text, for a tick label.
     *
     * @param[in] _value  the coordinate.
     * @return the text.
     */
    D_NODISCARD
    inline
    std::string
    format_scalar(
        DScalar _value
    )
    {
        return std::to_string(_value);
    }

    /**
     * @brief Builds the frame's optimum path in the scene's render space, each
     *        vertex heat-coloured by its metric.
     *
     * @param[in,out] _out      the scene, its bounds grown to hold the path.
     * @param[in]     _path     the path.
     * @param[in]     _display  the displayed axes, by index.
     * @param[in]     _mapper   the coordinate mapper.
     * @param[in]     _config   the configuration.
     * @param[in]     _spacing  the spacing between a discrete axis's cells.
     * @param[in]     _state    the state source.
     */
    inline
    void
    build_path(
        DScene&                         _out,
        const DPath&                    _path,
        const std::vector<std::size_t>& _display,
        const DCoordinateMapper&        _mapper,
        const DConfig&                  _config,
        DScalar                         _spacing,
        const DStateSource&             _state
    )
    {
        bool    any  = false;
        DScalar vmin = static_cast<DScalar>(0);
        DScalar vmax = static_cast<DScalar>(0);

        // the metric's range over the path
        for (std::size_t i = 0; i < _path.nodes.size(); ++i)
        {
            // no metric here
            if (!_path.nodes[i].value.has_value())
            {
                continue;
            }

            const DScalar v = _path.nodes[i].value.value();

            // the first metric: the range so far
            if (!any)
            {
                vmin = v;
                vmax = v;
                any  = true;
            }
            else
            {
                // a new low
                if (v < vmin)
                {
                    vmin = v;
                }

                // a new high
                if (v > vmax)
                {
                    vmax = v;
                }
            }
        }

        const DScalar span = vmax - vmin;

        // each vertex, placed and coloured
        for (std::size_t i = 0; i < _path.nodes.size(); ++i)
        {
            const DPathNode& node = _path.nodes[i];

            DVec<3, DScalar> coords;

            // its place on each displayed axis, three at most
            for (std::size_t d = 0;
                 ( (d < _display.size()) &&
                   (d < 3) );
                 ++d)
            {
                const std::size_t ax = _display[d];
                const DAxis&      a  = _state.axis_at(ax);

                const DScalar cv = (ax < node.coords.size())
                                      ? node.coords[ax]
                                      : static_cast<DScalar>(0);

                coords[d] = place(a,
                                  cv,
                                  _spacing);
            }

            DVec<3, DScalar> pos = _mapper.to_cartesian(coords);

            DRenderPathNode rn;

            rn.position = pos;

            // a metric to colour by, and a range to place it in
            if ( (node.value.has_value()) &&
                 (any)                    &&
                 (span > static_cast<DScalar>(0)) )
            {
                const DScalar t = (node.value.value() - vmin) / span;

                rn.color = _config.colors.sample(t,
                                                 _config.line.color.a);
            }
            else if ( (node.value.has_value()) &&
                      (any) )
            {
                rn.color = _config.colors.sample(static_cast<DScalar>(0.5),
                                                 _config.line.color.a);
            }
            else
            {
                rn.color = _config.line.color;
            }

            _out.bounds.include(to_point(pos));
            _out.path.nodes.push_back(static_cast<DRenderPathNode&&>(rn));
        }

        _out.path.thickness = _config.line.thickness;
        _out.path.style     = _config.line.style;

        return;
    }

    /**
     * @brief Makes the label and the ticks of one displayed axis.
     *
     * @param[in] _axis        the axis.
     * @param[in] _axis_index  its index among those displayed.
     * @param[in] _divisions   how many cells lie along it.
     * @param[in] _spacing     the spacing between a discrete axis's cells.
     * @param[in] _config      the configuration.
     * @return the decoration.
     */
    D_NODISCARD
    inline
    DAxisDecoration
    make_decoration(
        const DAxis&   _axis,
        std::size_t    _axis_index,
        std::size_t    _divisions,
        DScalar        _spacing,
        const DConfig& _config
    )
    {
        DAxisDecoration dec;

        dec.axis_index = _axis_index;

        // the axis's name
        if (_config.axes.show_labels)
        {
            dec.label = _axis.name;
        }

        // a tick at each division
        if (_config.axes.show_scales)
        {
            // each division
            for (std::size_t i = 0; i < _divisions; ++i)
            {
                const DScalar v = grid_value(_axis,
                                             i,
                                             _divisions);

                dec.tick_positions.push_back(place(_axis,
                                                   v,
                                                   _spacing));

                // a discrete axis's own label, where it has one
                if ( (_axis.kind == DAxisKind::discrete) &&
                     (i < _axis.labels.size()) )
                {
                    dec.tick_labels.push_back(_axis.labels[i]);
                }
                else
                {
                    dec.tick_labels.push_back(format_scalar(v));
                }
            }
        }

        return dec;
    }

    /**
     * @brief Says the placed extent of the first displayed axis, which a LOD
     *        cell's edge scales against.
     *
     * @param[in] _display  the displayed axes, by index.
     * @param[in] _state    the state source.
     * @param[in] _spacing  the spacing between a discrete axis's cells.
     * @return the extent; 1 when there is no axis, or it has no extent.
     */
    D_NODISCARD
    inline
    DScalar
    first_axis_extent(
        const std::vector<std::size_t>& _display,
        const DStateSource&             _state,
        DScalar                         _spacing
    )
    {
        // no displayed axis
        if (_display.empty())
        {
            return static_cast<DScalar>(1);
        }

        const DAxis& a0 = _state.axis_at(_display[0]);

        const DScalar lo = denormalize(a0,
                                       static_cast<DScalar>(0),
                                       _spacing);
        const DScalar hi = denormalize(a0,
                                       static_cast<DScalar>(1),
                                       _spacing);

        const DScalar extent = hi - lo;

        return (extent <= static_cast<DScalar>(0)) ? static_cast<DScalar>(1)
                                                   : extent;
    }

    /**
     * @brief Grows the scene's bounds to the whole displayed extent - every
     *        corner of [0, 1] on each displayed axis, mapped into render space
     *        - so that the camera frames the whole space, context and all.
     *
     * @param[in,out] _out      the scene.
     * @param[in]     _display  the displayed axes, by index.
     * @param[in]     _state    the state source.
     * @param[in]     _mapper   the coordinate mapper.
     * @param[in]     _spacing  the spacing between a discrete axis's cells.
     */
    inline
    void
    include_displayed_box(
        DScene&                         _out,
        const std::vector<std::size_t>& _display,
        const DStateSource&             _state,
        const DCoordinateMapper&        _mapper,
        DScalar                         _spacing
    )
    {
        const std::size_t dim     = _display.size();
        const std::size_t corners = (static_cast<std::size_t>(1) << dim);

        // each corner of the displayed box, to grow the bounds by
        for (std::size_t m = 0; m < corners; ++m)
        {
            DVec<3, DScalar> cc;

            // the corner's place on each displayed axis
            for (std::size_t d = 0;
                 ( (d < dim) &&
                   (d < 3) );
                 ++d)
            {
                const DScalar p = ((m >> d) & 1u) ? static_cast<DScalar>(1)
                                                  : static_cast<DScalar>(0);

                cc[d] = denormalize(_state.axis_at(_display[d]),
                                    p,
                                    _spacing);
            }

            _out.bounds.include(to_point(_mapper.to_cartesian(cc)));
        }

        return;
    }

    /**
     * @brief Builds LOD cells, which are normalised, as render cells.
     *
     * @note Each centre is denormalised on each axis and mapped into render
     *       space, its edge scaled by the cell's size against the first
     *       displayed axis's extent.
     *
     * @param[in,out] _out         the scene, its bounds grown to the whole
     *                             displayed extent (include_displayed_box).
     * @param[in]     _cells       the cells.
     * @param[in]     _display     the displayed axes, by index.
     * @param[in]     _state       the state source.
     * @param[in]     _mapper      the coordinate mapper.
     * @param[in]     _config      the configuration.
     * @param[in]     _frame       the frame.
     * @param[in]     _axis_count  how many axes the space has.
     */
    inline
    void
    build_lod_render_cells(
        DScene&                         _out,
        const std::vector<DLodCell>&    _cells,
        const std::vector<std::size_t>& _display,
        const DStateSource&             _state,
        const DCoordinateMapper&        _mapper,
        const DConfig&                  _config,
        std::size_t                     _frame,
        std::size_t                     _axis_count
    )
    {
        const DScalar     spacing    = _config.layout.spacing;
        const std::size_t dim        = _display.size();
        const DScalar     ref_extent = first_axis_extent(_display,
                                                         _state,
                                                         spacing);

        include_displayed_box(_out,
                              _display,
                              _state,
                              _mapper,
                              spacing);

        // place each cell
        for (std::size_t c = 0; c < _cells.size(); ++c)
        {
            const DLodCell& lc = _cells[c];

            DVec<3, DScalar> coords;

            // the cell's centre on each displayed axis
            for (std::size_t d = 0;
                 ( (d < dim) &&
                   (d < 3) );
                 ++d)
            {
                const DAxis& a = _state.axis_at(_display[d]);

                const DScalar cn = (d < lc.center.size())
                                      ? lc.center[d]
                                      : static_cast<DScalar>(0.5);

                coords[d] = denormalize(a,
                                        cn,
                                        spacing);
            }

            DVec<3, DScalar> pos = _mapper.to_cartesian(coords);

            DRenderCell cell;

            cell.level        = lc.level;
            cell.position     = pos;
            cell.size         = lc.size * ref_extent;
            cell.color        = _config.shape.color;
            cell.highlighted  = false;
            cell.source.level = lc.level;
            cell.source.indices.assign(_axis_count,
                                       0);

            // where the cell is in the space
            for (std::size_t d = 0;
                 ( (d < dim) &&
                   (d < lc.indices.size()) );
                 ++d)
            {
                cell.source.indices[_display[d]] = lc.indices[d];
            }

            cell.value = _state.value_at(cell.source,
                                         _frame);

            _out.cells.push_back(static_cast<DRenderCell&&>(cell));
        }

        return;
    }

NS_END  // internal

NS_END  // ui
NS_END  // djinterp

#endif  // floor, for now

#endif  // DJINTERP_TOOLS_UI_LENSES_COMMON_HPP
