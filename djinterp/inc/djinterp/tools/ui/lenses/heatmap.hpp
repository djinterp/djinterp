/*******************************************************************************
* djinterp [tools]                                                   heatmap.hpp
*
*   The heatmap lens (DLensMode::heatmap): the value mapping from the state
* space onto a scene.  It samples the cell metric over a grid of up to two axes
* into a dense DScalarField (which an image renderer draws directly) and also
* emits one value-coloured cell per present sample (which a 3D renderer draws as
* a coloured plane), then draws the optimum path.  Where the slice lens shows
* structure, the heatmap lens shows the value landscape.
*
*   Absent samples are left as NaN in the field and produce no cell.  Cells and
* the field share the metric range, so their colourings agree.
*
* HOW TO USE
* ----------
*   DHeatmapLens().build(state, config, frame) samples each cell's value over up
* to two display axes into the scene's field, adds one coloured cell per present
* sample, and draws the frame's path. It keeps no state, so one instance serves
* any number of builds. Draw its field with layout_field or field_svg, its cells
* with project_scene.
*
* OPTIONS
* -------
*   The config's lens.axes, at most two, empty for the first two (more is
* too_many_axes); colors, for cells and field alike; layout.coords and spacing
* for the cells. A continuous axis is sampled at a fixed resolution.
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
* path:      /inc/djinterp/tools/ui/lenses/heatmap.hpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.06.18
*                                                            revised: 2026.12.23
*******************************************************************************/

#ifndef DJINTERP_TOOLS_UI_LENSES_HEATMAP_HPP
#define DJINTERP_TOOLS_UI_LENSES_HEATMAP_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (README
// rule 5); its module's floor is C++11, but math/geometry/geometry_common.hpp,
// which it reaches, needs C++17. The owner's ruling: compile at every level
// first; port down only where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>  // std::size_t
#include <limits>   // std::numeric_limits
#include <memory>   // std::unique_ptr
#include <vector>   // std::vector
// djinterp [ui]
#include "../lens.hpp"               // DLens, DLensError, result, ok, err
#include "../coordinate_mapper.hpp"  // DCoordinateMapper and its factory
#include "./common.hpp"              // shared lens helpers (internal::)
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint32_t


NS_DJINTERP
NS_UI

// DHeatmapLens
//   class: maps the state space onto a scene by sampling the cell metric over
// up to two axes, producing a dense DScalarField and value-coloured cells.
// Stateless; one instance may serve any number of build() calls.
class DHeatmapLens final : public DLens
{
private:
    // DGrid
    //   struct: the grid a heatmap samples: the space's axis count, the axis
    // shown across and the one shown down (the same axis when only one is
    // shown), and how many cells lie along each.
    struct DGrid
    {
        std::size_t axis_n = 0;
        std::size_t w_axis = 0;
        std::size_t h_axis = 0;
        std::size_t width  = 0;
        std::size_t height = 1;
        bool        two_d  = false;
    };

public:
    /**
     * @brief Says the lens's mode: a heatmap (DLens).
     *
     * @return the mode.
     */
    D_NODISCARD
    DLensMode mode() const override
    {
        return DLensMode::heatmap;
    }

    /**
     * @brief Builds a heatmap of the metric over one or two displayed axes,
     *        coloured by the configuration's colormap, with the path over it
     *        (DLens).
     *
     * @param[in] _state   the state space.
     * @param[in] _config  the visualization's settings.
     * @param[in] _frame   the frame, from 0.
     * @return the scene, or the reason it could not be built.
     */
    D_NODISCARD
    DResult<DScene, DLensError> build(
        const DStateSource& _state,
        const DConfig&      _config,
        std::size_t         _frame
    ) const override
    {
        DResult<std::vector<std::size_t>, DLensError> checked =
            internal::checked_display_axes(_state,
                                           _config,
                                           _frame,
                                           m_max_display_axes);

        // nothing to lay out, or no such frame
        if (checked.is_err())
        {
            return err<DScene, DLensError>(checked.error());
        }

        const std::vector<std::size_t>& display = checked.value();

        // set up
        std::unique_ptr<DCoordinateMapper> mapper =
            make_coordinate_mapper(_config.layout.coords);

        const DScalar spacing = _config.layout.spacing;
        DGrid         grid;

        grid.axis_n = _state.axis_count();
        grid.two_d  = (display.size() >= 2);
        grid.w_axis = display[0];
        grid.h_axis = grid.two_d ? display[1] : display[0];
        grid.width  = internal::axis_divisions(_state.axis_at(grid.w_axis),
                                               m_default_divisions);
        grid.height = grid.two_d
            ? internal::axis_divisions(_state.axis_at(grid.h_axis),
                                       m_default_divisions)
            : static_cast<std::size_t>(1);

        DScene out;
        out.dimensions = static_cast<re_std::uint32_t>(display.size());

        DScalarField field = m_sample(_state,
                                      grid,
                                      _frame);

        m_add_cells(out,
                    field,
                    _state,
                    grid,
                    *mapper,
                    _config);
        out.field = just(static_cast<DScalarField&&>(field));

        // path
        internal::build_path(out,
                             _state.current_path(_frame),
                             display,
                             *mapper,
                             _config,
                             spacing,
                             _state);

        // axis decorations
        if ( (_config.axes.show_labels) ||
             (_config.axes.show_scales) )
        {
            out.axes.push_back(
                internal::make_decoration(_state.axis_at(grid.w_axis),
                                          grid.w_axis,
                                          grid.width,
                                          spacing,
                                          _config));

            // the second axis's decoration, where there is one
            if (grid.two_d)
            {
                out.axes.push_back(
                    internal::make_decoration(_state.axis_at(grid.h_axis),
                                              grid.h_axis,
                                              grid.height,
                                              spacing,
                                              _config));
            }
        }

        return ok<DScene, DLensError>(static_cast<DScene&&>(out));
    }

private:
    /**
     * @brief Makes a cell's address at full resolution.
     *
     * @param[in] _grid  the grid.
     * @param[in] _i     its index on the axis across.
     * @param[in] _j     its index on the axis down, where there is one.
     * @return the address, every other axis at 0.
     */
    static
    DCellAddress m_address(
        const DGrid& _grid,
        std::size_t  _i,
        std::size_t  _j
    )
    {
        DCellAddress addr;

        addr.level = 0;
        addr.indices.assign(_grid.axis_n,
                            0);
        addr.indices[_grid.w_axis] = _i;

        // the second axis, where there is one
        if (_grid.two_d)
        {
            addr.indices[_grid.h_axis] = _j;
        }

        return addr;
    }

    /**
     * @brief Samples the metric over the grid.
     *
     * @param[in] _state  the state space.
     * @param[in] _grid   the grid.
     * @param[in] _frame  the frame.
     * @return the field: NaN where a cell has no value, and the range of the
     *         values present, 0 to 1 when there are none.
     */
    static
    DScalarField m_sample(
        const DStateSource& _state,
        const DGrid&        _grid,
        std::size_t         _frame
    )
    {
        DScalarField field;

        field.width  = static_cast<re_std::uint32_t>(_grid.width);
        field.height = static_cast<re_std::uint32_t>(_grid.height);

        const DScalar nan = std::numeric_limits<DScalar>::quiet_NaN();

        field.values.assign(_grid.width * _grid.height,
                            nan);

        bool    any  = false;
        DScalar vmin = static_cast<DScalar>(0);
        DScalar vmax = static_cast<DScalar>(0);

        // each row of the grid
        for (std::size_t j = 0; j < _grid.height; ++j)
        {
            // each cell of the row
            for (std::size_t i = 0; i < _grid.width; ++i)
            {
                DMaybe<DScalar> v = _state.value_at(m_address(_grid,
                                                              i,
                                                              j),
                                                    _frame);

                // no value here: the cell stays absent
                if (!v.has_value())
                {
                    continue;
                }

                const DScalar val = v.value();

                field.values[j * _grid.width + i] = val;

                // the first value: the range so far
                if (!any)
                {
                    vmin = val;
                    vmax = val;
                    any  = true;
                }
                else
                {
                    // a new low
                    if (val < vmin)
                    {
                        vmin = val;
                    }

                    // a new high
                    if (val > vmax)
                    {
                        vmax = val;
                    }
                }
            }
        }

        field.min_value = any ? vmin : static_cast<DScalar>(0);
        field.max_value = any ? vmax : static_cast<DScalar>(1);

        return field;
    }

    /**
     * @brief Adds one cell per present sample, placed by its grid position and
     *        coloured by where its value falls in the field's range.
     *
     * @param[in,out] _out     the scene.
     * @param[in]     _field   the field.
     * @param[in]     _state   the state space.
     * @param[in]     _grid    the grid.
     * @param[in]     _mapper  the coordinate mapper.
     * @param[in]     _config  the visualization's settings.
     */
    static
    void m_add_cells(
        DScene&                  _out,
        const DScalarField&      _field,
        const DStateSource&      _state,
        const DGrid&             _grid,
        const DCoordinateMapper& _mapper,
        const DConfig&           _config
    )
    {
        const DScalar span    = _field.max_value - _field.min_value;
        const DScalar spacing = _config.layout.spacing;

        // each row of the grid
        for (std::size_t j = 0; j < _grid.height; ++j)
        {
            // each sampled cell, coloured by where its value falls in the range
            for (std::size_t i = 0; i < _grid.width; ++i)
            {
                DScalar val = _field.values[j * _grid.width + i];

                // NaN marks an absent sample: no cell
                if (val != val)
                {
                    continue;
                }

                DVec<3, DScalar> coords;

                const DAxis& wa = _state.axis_at(_grid.w_axis);

                coords[0] = internal::place(wa,
                                            internal::grid_value(wa,
                                                                 i,
                                                                 _grid.width),
                                            spacing);

                // the second axis's place, where there is one
                if (_grid.two_d)
                {
                    const DAxis& ha = _state.axis_at(_grid.h_axis);

                    coords[1] = internal::place(
                        ha,
                        internal::grid_value(ha,
                                             j,
                                             _grid.height),
                        spacing);
                }

                DVec<3, DScalar> pos = _mapper.to_cartesian(coords);

                const DScalar t = (span > static_cast<DScalar>(0))
                                     ? (val - _field.min_value) / span
                                     : static_cast<DScalar>(0.5);

                DRenderCell cell;

                cell.level       = 0;
                cell.position    = pos;
                cell.size        = static_cast<DScalar>(1);
                cell.color       = _config.colors.sample(t,
                                                         _config.shape.color.a);
                cell.highlighted = false;
                cell.value       = just(val);
                cell.source      = m_address(_grid,
                                             i,
                                             j);

                _out.bounds.include(to_point(pos));
                _out.cells.push_back(static_cast<DRenderCell&&>(cell));
            }
        }

        return;
    }

    static constexpr std::size_t m_max_display_axes  = 2;
    static constexpr std::size_t m_default_divisions = 8;
};

NS_END  // ui
NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_TOOLS_UI_LENSES_HEATMAP_HPP
