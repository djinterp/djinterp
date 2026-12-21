/*******************************************************************************
* djinterp [tools]                                                       lod.hpp
*
*   The level-of-detail scheme and the focus-plus-context cell generator that
* produces the "nested" multi-resolution layout: a coarse level covering the
* whole space, then progressively finer levels concentrated around a focus
* point.  Everything here is in normalised [0, 1] axis space and depends only
* on `scalar` — it knows nothing about coordinate systems, the scene, or the
* renderer, so a lens turns these cells into render geometry separately.
*
* HOW TO USE
* ----------
*   generate_lod_cells(dim, focus, scheme, visible_levels, window_radius) gives
* the nested layout over dim axes in normalised [0, 1] space, the focus one
* coordinate per axis: level 0 fills the space, and each finer level adds the
* cells within window_radius cells of the focus. A lens maps the cells into
* render space; the slice lens does, for a config whose layout.visible_levels is
* above 1, focused on the path's last vertex.
*
* OPTIONS
* -------
*   DLodScheme: base_resolution, the cells along each axis at level 0 (1);
* branching, the factor to each next level, one entry per level, and
* default_branching (2) past its end. divisions_at(level) and
* branching_at(level) read it. window_radius is 1 unless given.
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
* path:      /inc/djinterp/tools/ui/lod.hpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.06.18
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_TOOLS_UI_LOD_HPP
#define DJINTERP_TOOLS_UI_LOD_HPP 1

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
#include "./types.hpp"  // DScalar, NS_UI
// re_std
#include "../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint32_t


NS_DJINTERP
NS_UI

// DLodScheme
//   struct: how each level subdivides.  divisions_at(level) is the number of
// cells along each axis at that level: `base_resolution` at level 0, multiplied
// by the per-level branching factor at each deeper level.  `branching` supplies
// the factor for each level; `default_branching` covers levels beyond it.
struct DLodScheme
{
    // data
    std::size_t                   base_resolution   = 1;
    std::size_t                   default_branching = 2;
    std::vector<re_std::uint32_t> branching;

    // queries

    /**
     * @brief Says the factor a level is subdivided by to reach the level below
     *        it.
     *
     * @param[in] _level  the level.
     * @return the factor; default_branching where the scheme gives none, or 0.
     */
    D_NODISCARD
    std::size_t branching_at(
        std::size_t _level
    ) const
    {
        // the scheme gives the level a factor
        if (_level < branching.size())
        {
            const std::size_t b = static_cast<std::size_t>(branching[_level]);

            return (b == 0) ? default_branching : b;
        }

        return default_branching;
    }

    /**
     * @brief Says how many cells a level has along each axis.
     *
     * @param[in] _level  the level.
     * @return how many.
     */
    D_NODISCARD
    std::size_t divisions_at(
        std::size_t _level
    ) const
    {
        std::size_t d = (base_resolution == 0) ? 1 : base_resolution;

        // each level down multiplies the cells
        for (std::size_t k = 0; k < _level; ++k)
        {
            d *= branching_at(k);
        }

        return d;
    }
};

// DLodCell
//   struct: one cell of the multi-resolution layout in normalised axis space.
// `level` and `indices` address it within its level; `center` is its centre in
// [0, 1] per displayed axis; `size` is its fractional edge (1 / divisions).
struct DLodCell
{
    re_std::uint32_t         level = 0;
    std::vector<std::size_t> indices;
    std::vector<DScalar>     center;
    DScalar                  size  = 1.0;
};

NS_INTERNAL

    /**
     * @brief Finds the window of cells a level shows on one axis.
     *
     * @note The whole grid at level 0; else the cells within the radius of the
     *       one the focus falls in, the window held to the grid.
     *
     * @param[in]  _level          the level.
     * @param[in]  _divisions      how many cells it has along the axis.
     * @param[in]  _focus          the focus, held to [0, 1].
     * @param[in]  _window_radius  how many cells either side of the focus are
     *                             shown.
     * @param[out] _lo             receives the window's first cell.
     * @param[out] _hi             receives its last.
     */
    inline
    void
    lod_window(
        std::size_t  _level,
        std::size_t  _divisions,
        DScalar      _focus,
        std::size_t  _window_radius,
        std::size_t& _lo,
        std::size_t& _hi
    )
    {
        // level 0: the whole grid
        if (_level == 0)
        {
            _lo = 0;
            _hi = _divisions - 1;

            return;
        }

        DScalar f = _focus;

        // below 0: held at 0
        if (f < static_cast<DScalar>(0))
        {
            f = static_cast<DScalar>(0);
        }

        // above 1: held at 1
        if (f > static_cast<DScalar>(1))
        {
            f = static_cast<DScalar>(1);
        }

        std::size_t fc =
            static_cast<std::size_t>(f * static_cast<DScalar>(_divisions));

        // at 1: the last cell
        if (fc >= _divisions)
        {
            fc = _divisions - 1;
        }

        _lo = (fc > _window_radius) ? (fc - _window_radius) : 0;
        _hi = fc + _window_radius;

        // the window held to the grid
        if (_hi >= _divisions)
        {
            _hi = _divisions - 1;
        }

        return;
    }

NS_END  // internal

/**
 * @brief Builds the focus-plus-context cell set over the displayed axes.
 *
 * @param[in] _dim             how many axes are displayed.
 * @param[in] _focus           the focus, normalised to [0, 1] on each axis; 0.5
 *                             on an axis it does not reach.
 * @param[in] _scheme          how each level is subdivided.
 * @param[in] _visible_levels  how many levels, from the coarsest.
 * @param[in] _window_radius   how many cells out from the focus a finer level
 *                             reaches.
 * @return the cells, coarsest level first; none with no axes or no levels.
 *
 * The coarsest level, 0, fills the space; every finer level adds a window of
 * cells around the focus, so detail concentrates near it while the coarse
 * context remains. Cells of different levels overlap, since they nest, as
 * wireframe rendering wants.
 */
D_NODISCARD inline
std::vector<DLodCell>
generate_lod_cells(
    std::size_t                 _dim,
    const std::vector<DScalar>& _focus,
    const DLodScheme&           _scheme,
    std::size_t                 _visible_levels,
    std::size_t                 _window_radius = 1
)
{
    std::vector<DLodCell> out;

    // no axes, or no levels: no cells
    if ( (_dim == 0) ||
         (_visible_levels == 0) )
    {
        return out;
    }

    // each level, coarsest first
    for (std::size_t level = 0; level < _visible_levels; ++level)
    {
        std::size_t divisions = _scheme.divisions_at(level);

        // a level is at least one cell
        if (divisions == 0)
        {
            divisions = 1;
        }

        // per-axis index window: the full grid at level 0, else a box around
        // the focus cell at this level
        std::vector<std::size_t> lo(_dim);
        std::vector<std::size_t> hi(_dim);

        // each axis's window
        for (std::size_t a = 0; a < _dim; ++a)
        {
            const DScalar focus = (a < _focus.size())
                                     ? _focus[a]
                                     : static_cast<DScalar>(0.5);

            internal::lod_window(level,
                                 divisions,
                                 focus,
                                 _window_radius,
                                 lo[a],
                                 hi[a]);
        }

        // iterate the index box across all axes
        std::vector<std::size_t> counts(_dim);
        std::size_t              total = 1;

        // how many cells the window has on each axis, and in all
        for (std::size_t a = 0; a < _dim; ++a)
        {
            counts[a] = hi[a] - lo[a] + 1;
            total     *= counts[a];
        }

        // each cell of the window
        for (std::size_t n = 0; n < total; ++n)
        {
            DLodCell cell;

            cell.level = static_cast<re_std::uint32_t>(level);
            cell.indices.resize(_dim);
            cell.center.resize(_dim);
            cell.size = static_cast<DScalar>(1)
                        / static_cast<DScalar>(divisions);

            std::size_t rem = n;

            // the cell's index and centre on each axis
            for (std::size_t a = 0; a < _dim; ++a)
            {
                const std::size_t idx = lo[a] + (rem % counts[a]);
                rem /= counts[a];

                cell.indices[a] = idx;
                cell.center[a]  =
                    (static_cast<DScalar>(idx) + static_cast<DScalar>(0.5)) /
                    static_cast<DScalar>(divisions);
            }

            out.push_back(static_cast<DLodCell&&>(cell));
        }
    }

    return out;
}

NS_END  // ui
NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_TOOLS_UI_LOD_HPP
