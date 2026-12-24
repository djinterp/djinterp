/*******************************************************************************
* djinterp [tools]                                                     slice.hpp
*
*   The slice lens (DLensMode::slice): the structural mapping from the state
* space onto a scene.  It lays up to three axes out spatially, holds the rest
* fixed (the "slice"), and draws the frame's optimum path heat-coloured by each
* node's metric.  When the configuration asks for more than one visible level
* the cells are the nested, focus-plus-context layout from lod.hpp (coarse
* context everywhere, fine detail around the optimum); otherwise a single flat
* grid.  Cells are structural — colouring the value landscape is the heatmap
* lens's role.
*
*   Grid cells, LOD cells, and path vertices all pass through the one placement
* rule and the same DCoordinateMapper, so they share a render space.
*
*   Fixed (non-displayed) axes are held at index 0 until the configuration grows
* a per-axis slice selection.
*
* HOW TO USE
* ----------
*   DSliceLens().build(state, config, frame) lays up to three display axes out
* as a grid of structural cells, the other axes held at index 0, and draws the
* frame's path through it, coloured by each node's metric. It keeps no state, so
* one instance serves any number of builds. Draw it with project_scene.
*
* OPTIONS
* -------
*   The config's lens.axes, at most three, empty for the first three (more is
* too_many_axes); layout.coords and spacing; layout.visible_levels, above 1 for
* the nested layout, with shapes_per_level its branching, focused on the path's
* last vertex; colors and line for the path.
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
* path:      /inc/djinterp/tools/ui/lenses/slice.hpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.06.18
*                                                            revised: 2026.12.23
*******************************************************************************/

#ifndef DJINTERP_TOOLS_UI_LENSES_SLICE_HPP
#define DJINTERP_TOOLS_UI_LENSES_SLICE_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (README
// rule 5); its module's floor is C++11, but math/geometry/geometry_common.hpp,
// which it reaches, needs C++17. The owner's ruling: compile at every level
// first; port down only where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>  // std::size_t
#include <memory>   // std::unique_ptr
#include <vector>   // std::vector
// djinterp [ui]
#include "../lens.hpp"               // DLens, DLensError, result, ok, err
#include "../coordinate_mapper.hpp"  // DCoordinateMapper and its factory
#include "../lod.hpp"                // DLodScheme, generate_lod_cells
#include "./common.hpp"              // shared lens helpers (internal::)
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint32_t


NS_DJINTERP
NS_UI

// DSliceLens
//   class: maps the state space onto a scene as a (optionally nested) grid of
// structural cells with the optimum path drawn through it.  Stateless; one
// instance may serve any number of build() calls.
class DSliceLens final : public DLens
{
public:
    /**
     * @brief Says the lens's mode: a slice (DLens).
     *
     * @return the mode.
     */
    D_NODISCARD
    DLensMode mode() const override
    {
        return DLensMode::slice;
    }

    /**
     * @brief Builds a grid of structural cells over up to three displayed axes,
     *        nested around the focus where more than one level is visible, with
     *        the path drawn through it (DLens).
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

        const std::size_t               axis_n  = _state.axis_count();
        const std::vector<std::size_t>& display = checked.value();

        // set up
        std::unique_ptr<DCoordinateMapper> mapper =
            make_coordinate_mapper(_config.layout.coords);

        const DScalar spacing = _config.layout.spacing;

        // data-resolution divisions per display axis
        // (decorations, flat grid)
        std::vector<std::size_t> divs;
        divs.reserve(display.size());

        // each displayed axis's divisions
        for (std::size_t d = 0; d < display.size(); ++d)
        {
            divs.push_back(
                internal::axis_divisions(_state.axis_at(display[d]),
                                         m_default_divisions));
        }

        DScene out;
        out.dimensions = static_cast<re_std::uint32_t>(display.size());

        // cells
        if (_config.layout.visible_levels > 1)
        {
            m_build_nested_cells(out,
                                 _state,
                                 _config,
                                 _frame,
                                 *mapper,
                                 display,
                                 axis_n);
        }
        else
        {
            m_build_flat_cells(out,
                               _state,
                               _config,
                               _frame,
                               *mapper,
                               display,
                               divs,
                               spacing,
                               axis_n);
        }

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
            // each displayed axis's decoration
            for (std::size_t d = 0; d < display.size(); ++d)
            {
                out.axes.push_back(
                    internal::make_decoration(_state.axis_at(display[d]),
                                              display[d],
                                              divs[d],
                                              spacing,
                                              _config));
            }
        }

        return ok<DScene, DLensError>(static_cast<DScene&&>(out));
    }

private:
    /**
     * @brief Builds a single-level grid: one cell for each combination of the
     *        displayed axes' indices, the rest of the space held at index 0.
     *
     * @param[in,out] _out         the scene.
     * @param[in]     _state       the state space.
     * @param[in]     _config      the visualization's settings.
     * @param[in]     _frame       the frame.
     * @param[in]     _mapper      the coordinate mapper.
     * @param[in]     _display     the displayed axes.
     * @param[in]     _divs        how many cells lie along each.
     * @param[in]     _spacing     the spacing between a discrete axis's cells.
     * @param[in]     _axis_count  how many axes the space has.
     */
    static
    void m_build_flat_cells(
        DScene&                         _out,
        const DStateSource&             _state,
        const DConfig&                  _config,
        std::size_t                     _frame,
        const DCoordinateMapper&        _mapper,
        const std::vector<std::size_t>& _display,
        const std::vector<std::size_t>& _divs,
        DScalar                         _spacing,
        std::size_t                     _axis_count
    )
    {
        std::size_t total = 1;

        // how many cells the grid has
        for (std::size_t d = 0; d < _divs.size(); ++d)
        {
            total *= _divs[d];
        }

        // each cell of the grid
        for (std::size_t n = 0; n < total; ++n)
        {
            std::vector<std::size_t> grid_index(_display.size());
            std::size_t              rem = n;

            // the cell's index on each displayed axis
            for (std::size_t d = 0; d < _display.size(); ++d)
            {
                grid_index[d] = rem % _divs[d];
                rem           /= _divs[d];
            }

            DVec<3, DScalar> coords;

            // its place on each displayed axis, three at most
            for (std::size_t d = 0;
                 ( (d < _display.size()) &&
                   (d < 3) );
                 ++d)
            {
                const DAxis& ax = _state.axis_at(_display[d]);

                coords[d] = internal::place(ax,
                                            internal::grid_value(ax,
                                                                 grid_index[d],
                                                                 _divs[d]),
                                            _spacing);
            }

            DVec<3, DScalar> pos = _mapper.to_cartesian(coords);

            DRenderCell cell;

            cell.level        = 0;
            cell.position     = pos;
            cell.size         = static_cast<DScalar>(1);
            cell.color        = _config.shape.color;
            cell.highlighted  = false;
            cell.source.level = 0;
            cell.source.indices.assign(_axis_count,
                                       0);

            // where the cell is in the space
            for (std::size_t d = 0; d < _display.size(); ++d)
            {
                cell.source.indices[_display[d]] = grid_index[d];
            }

            cell.value = _state.value_at(cell.source,
                                         _frame);

            _out.bounds.include(to_point(pos));
            _out.cells.push_back(static_cast<DRenderCell&&>(cell));
        }

        return;
    }

    /**
     * @brief Builds the focus-plus-context levels, focused on the optimum
     *        path's current end.
     *
     * @param[in,out] _out         the scene.
     * @param[in]     _state       the state space.
     * @param[in]     _config      the visualization's settings.
     * @param[in]     _frame       the frame.
     * @param[in]     _mapper      the coordinate mapper.
     * @param[in]     _display     the displayed axes.
     * @param[in]     _axis_count  how many axes the space has.
     */
    static
    void m_build_nested_cells(
        DScene&                         _out,
        const DStateSource&             _state,
        const DConfig&                  _config,
        std::size_t                     _frame,
        const DCoordinateMapper&        _mapper,
        const std::vector<std::size_t>& _display,
        std::size_t                     _axis_count
    )
    {
        std::vector<DScalar> focus =
            m_compute_focus(_state.current_path(_frame),
                            _display,
                            _state);

        DLodScheme scheme;

        scheme.base_resolution   = 1;
        scheme.default_branching = 2;
        scheme.branching         = _config.layout.shapes_per_level;

        std::vector<DLodCell> cells =
            generate_lod_cells(_display.size(),
                               focus,
                               scheme,
                               _config.layout.visible_levels,
                               m_focus_window);

        internal::build_lod_render_cells(_out,
                                         cells,
                                         _display,
                                         _state,
                                         _mapper,
                                         _config,
                                         _frame,
                                         _axis_count);

        return;
    }

    /**
     * @brief Finds the focus from the optimum path's last vertex.
     *
     * @param[in] _path     the path.
     * @param[in] _display  the displayed axes.
     * @param[in] _state    the state space.
     * @return the focus, normalised to [0, 1] on each displayed axis; the
     *         centre when there is no vertex.
     */
    D_NODISCARD static
    std::vector<DScalar> m_compute_focus(
        const DPath&                    _path,
        const std::vector<std::size_t>& _display,
        const DStateSource&             _state
    )
    {
        std::vector<DScalar> focus(_display.size(),
                                   static_cast<DScalar>(0.5));

        // no path: the centre
        if (_path.nodes.empty())
        {
            return focus;
        }

        const DPathNode& node = _path.nodes.back();

        // each displayed axis, from the path's last vertex
        for (std::size_t d = 0; d < _display.size(); ++d)
        {
            const std::size_t ax = _display[d];

            // the vertex reaches the axis
            if (ax < node.coords.size())
            {
                focus[d] = internal::normalize_coord(_state.axis_at(ax),
                                                     node.coords[ax]);
            }
        }

        return focus;
    }

    static constexpr std::size_t m_max_display_axes  = 3;
    static constexpr std::size_t m_default_divisions = 8;
    static constexpr std::size_t m_focus_window      = 1;
};

NS_END  // ui
NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_TOOLS_UI_LENSES_SLICE_HPP
