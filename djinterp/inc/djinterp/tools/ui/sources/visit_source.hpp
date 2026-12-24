/*******************************************************************************
* djinterp [tools]                                              visit_source.hpp
*
* A state source that counts visits.
*   Many searches are best seen as something moving through a discrete space
* over time: a pathfinder expanding cells, a parser trying rules at positions.
* DVisitSource records each visit as a cell and a frame, and reports, for any
* cell and frame, how many visits the cell had received by then - the heat a
* heatmap lens draws. The path at each frame comes from a function the caller
* supplies (the current best path, a call stack), or is empty.
*   Every axis must be discrete; its labels are its cells. Visits may arrive in
* any order, though recording them in frame order is cheapest. A count is one
* binary search, so a lens samples any frame at the cost of one search per
* cell. (Per the style guide these bodies would normally move to a .cpp; they
* are inline here to keep djinterp::ui header-only.)
*
* HOW TO USE
* ----------
*   Make one over discrete axes and a frame count, with a path function if the
* frames have paths: `DVisitSource v(axes, frames, paths);`. visit(indices,
* frame) records a visit, or returns false and records nothing for a cell
* outside the space; count, total and first_visit read one cell. As a
* DStateSource, a cell's value at a frame is its count up to that frame, nothing
* if unvisited; the heatmap lens draws it.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. Every axis must be
* discrete, its labels its cells. Visits may come in any order; frame order is
* cheapest.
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
* path:      /inc/djinterp/tools/ui/sources/visit_source.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.23
*                                                            revised: 2026.12.23
*******************************************************************************/

#ifndef DJINTERP_TOOLS_UI_SOURCES_VISIT_SOURCE_HPP
#define DJINTERP_TOOLS_UI_SOURCES_VISIT_SOURCE_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (README
// rule 5); its module's floor is C++11, but math/geometry/geometry_common.hpp,
// which it reaches, needs C++17. The owner's ruling: compile at every level
// first; port down only where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <algorithm>   // std::upper_bound
#include <cstddef>     // std::size_t
#include <functional>  // std::function
#include <utility>     // std::move
#include <vector>      // std::vector
// djinterp [ui]
#include "../state.hpp"  // DStateSource, DAxis, DCellAddress, DPath,
                         // DMaybe


NS_DJINTERP
NS_UI

NS_INTERNAL

    // no_index
    //   constant: a cell outside a DVisitSource's space.
    constexpr std::size_t no_index = static_cast<std::size_t>(-1);

NS_END  // internal

// DVisitSource
//   class: a DStateSource whose cell values are visit counts over time. A
// cell's value at a frame is the number of visits it had received up to and
// including that frame, or nothing if it had received none.
class DVisitSource final : public DStateSource
{
public:
    // path_fn
    //   type: the path at a frame.
    using path_fn = std::function<DPath(std::size_t)>;

    /**
     * @brief A space of axes over a number of frames, with no visits yet.
     *
     * @param[in] _axes         the axes, taken; a discrete axis's labels are
     *                          its cells.
     * @param[in] _frame_count  how many frames.
     * @param[in] _paths        what gives the path at a frame; empty for none.
     */
    DVisitSource(
        std::vector<DAxis> _axes,
        std::size_t        _frame_count,
        path_fn            _paths = path_fn()
    )
        : m_axes(std::move(_axes)),
          m_frames(_frame_count),
          m_paths(std::move(_paths))
    {
        std::size_t cells = 1;

        // row-major strides over the axes' label counts
        m_strides.assign(m_axes.size(),
                         0);

        // each axis's stride, the last axis's 1
        for (std::size_t i = m_axes.size(); i-- > 0; )
        {
            m_strides[i] = cells;
            cells        *= m_axes[i].count();
        }

        m_visits.resize(m_axes.empty() ? 0 : cells);
    }

    /**
     * @brief Records a visit to a cell in a frame.
     *
     * @param[in] _indices  the cell's index on each axis.
     * @param[in] _frame    the frame.
     * @return `true` if it was recorded; `false`, recording nothing, when the
     *         cell is outside the space.
     */
    bool visit(
        const std::vector<std::size_t>& _indices,
        std::size_t                     _frame
    )
    {
        const std::size_t at = m_flat(_indices);

        // a cell outside the space cannot be visited
        if (at == internal::no_index)
        {
            return false;
        }

        std::vector<std::size_t>& frames = m_visits[at];

        // appending is the usual case; an earlier frame is inserted in order
        frames.insert(std::upper_bound(frames.begin(),
                                       frames.end(),
                                       _frame),
                      _frame);

        return true;
    }

    /**
     * @brief Counts the visits to a cell in frames up to and including a frame.
     *
     * @param[in] _indices  the cell's index on each axis.
     * @param[in] _frame    the frame.
     * @return the count; 0 outside the space.
     */
    D_NODISCARD
    std::size_t count(
        const std::vector<std::size_t>& _indices,
        std::size_t                     _frame
    ) const
    {
        const std::size_t at = m_flat(_indices);

        // outside the space: no visits
        if (at == internal::no_index)
        {
            return 0;
        }

        const std::vector<std::size_t>& frames = m_visits[at];

        return static_cast<std::size_t>(
            std::upper_bound(frames.begin(),
                             frames.end(),
                             _frame) -
            frames.begin());
    }

    /**
     * @brief Counts every visit to a cell.
     *
     * @param[in] _indices  the cell's index on each axis.
     * @return the count; 0 outside the space.
     */
    D_NODISCARD
    std::size_t total(
        const std::vector<std::size_t>& _indices
    ) const
    {
        const std::size_t at = m_flat(_indices);

        return (at == internal::no_index) ? 0 : m_visits[at].size();
    }

    /**
     * @brief The frame of the first visit to a cell.
     *
     * @param[in] _indices  the cell's index on each axis.
     * @return the frame, or nothing when the cell was never visited or is
     *         outside the space.
     */
    D_NODISCARD
    DMaybe<std::size_t> first_visit(
        const std::vector<std::size_t>& _indices
    ) const
    {
        const std::size_t at = m_flat(_indices);

        // outside the space, or never visited
        if ( (at == internal::no_index) ||
             (m_visits[at].empty()) )
        {
            return nothing<std::size_t>();
        }

        return just(m_visits[at].front());
    }

    /**
     * @brief Says how many cells the space has.
     *
     * @return how many.
     */
    D_NODISCARD
    std::size_t cell_count() const
    {
        return m_visits.size();
    }

    /**
     * @brief Says how many axes the space has (DStateSource).
     *
     * @return how many.
     */
    D_NODISCARD
    std::size_t axis_count() const override
    {
        return m_axes.size();
    }

    /**
     * @brief Says how many frames there are (DStateSource).
     *
     * @return how many.
     */
    D_NODISCARD
    std::size_t frame_count() const override
    {
        return m_frames;
    }

    /**
     * @brief An axis, by its index (DStateSource).
     *
     * @param[in] _index  the index, from 0.
     * @return the axis.
     */
    D_NODISCARD
    const DAxis& axis_at(
        std::size_t _index
    ) const override
    {
        return m_axes[_index];
    }

    /**
     * @brief The visit count at a frame, as a scalar (DStateSource).
     *
     * @param[in] _cell   the cell.
     * @param[in] _frame  the frame.
     * @return the count; nothing for an unvisited cell, and for any level but
     *         0, since visits are recorded at full resolution.
     */
    D_NODISCARD
    DMaybe<DScalar> value_at(
        const DCellAddress& _cell,
        std::size_t         _frame
    ) const override
    {
        // a coarser level: visits are recorded at full resolution only
        if (_cell.level != 0)
        {
            return nothing<DScalar>();
        }

        const std::size_t n = count(_cell.indices,
                                    _frame);

        // not visited by the frame
        if (n == 0)
        {
            return nothing<DScalar>();
        }

        return just(static_cast<DScalar>(n));
    }

    /**
     * @brief The caller's path at a frame (DStateSource).
     *
     * @param[in] _frame  the frame.
     * @return the path, kept: the reference stays valid until another frame is
     *         asked for.
     */
    D_NODISCARD
    const DPath& current_path(
        std::size_t _frame
    ) const override
    {
        // no path function: every frame's path is empty
        if (!m_paths)
        {
            return m_path;
        }

        // another frame's path: asked for, and kept
        if (_frame != m_path_frame)
        {
            m_path       = m_paths(_frame);
            m_path_frame = _frame;
        }

        return m_path;
    }

private:
    /**
     * @brief Says the index of a cell in m_visits.
     *
     * @param[in] _indices  the cell's index on each axis.
     * @return the index; internal::no_index outside the space.
     */
    D_NODISCARD
    std::size_t m_flat(
        const std::vector<std::size_t>& _indices
    ) const
    {
        // the wrong number of indices, or no axes
        if ( (_indices.size() != m_axes.size()) ||
             (m_axes.empty()) )
        {
            return internal::no_index;
        }

        std::size_t at = 0;

        // each index, by its axis's stride
        for (std::size_t i = 0; i < _indices.size(); ++i)
        {
            // an index past its axis' labels is outside the space
            if (_indices[i] >= m_axes[i].count())
            {
                return internal::no_index;
            }

            at += _indices[i] * m_strides[i];
        }

        return at;
    }

    std::vector<DAxis>                    m_axes;
    std::size_t                           m_frames;
    std::vector<std::size_t>              m_strides;
    std::vector<std::vector<std::size_t>> m_visits;
    path_fn                               m_paths;
    mutable DPath                         m_path;
    mutable std::size_t                   m_path_frame = internal::no_index;
};

NS_END  // ui
NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_TOOLS_UI_SOURCES_VISIT_SOURCE_HPP
