/*******************************************************************************
* djinterp [tools]                                                     state.hpp
*
*   The UI-framework-agnostic state / value model (roadmap phase 1a).  Describes
* the n-dimensional discrete state space (its `axis`es), addresses a cell of the
* multi-resolution grid (`DCellAddress`), and carries the optimum `path` through
* the space at each frame.  `DStateSource` is the abstract provider every
* frontend and lens reads from; `DInMemoryStateSource` is a simple concrete
* implementation.
*
* HOW TO USE
* ----------
*   Describe the space as axes: each continuous, over [min, max], or discrete,
* its labels its values. A DCellAddress names a cell by its level, 0 being the
* whole space, and one index per axis at that level.
*   Everything is read through a DStateSource. For a large or streaming source,
* implement its five calls: axis_count, axis_at, frame_count, current_path at a
* frame, and value_at a cell and frame, nothing where the cell has no value. For
* data already in hand, give DInMemoryStateSource the axes, one path per frame
* and a value_fn. DVisitSource (sources/) is a ready one for counts over time.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. A state source is data,
* and a visualization's settings are config.hpp's.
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
* path:      /inc/djinterp/tools/ui/state.hpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.06.18
*                                                            revised: 2026.12.23
*******************************************************************************/

#ifndef DJINTERP_TOOLS_UI_STATE_HPP
#define DJINTERP_TOOLS_UI_STATE_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (README
// rule 5); its module's floor is C++11, but math/geometry/geometry_common.hpp,
// which it reaches, needs C++17. The owner's ruling: compile at every level
// first; port down only where something needs it.
#include "../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>     // std::size_t
#include <functional>  // std::function
#include <string>      // std::string
#include <vector>      // std::vector
// djinterp
#include "../../cpp/functional/maybe.hpp"  // DMaybe<T>, just, nothing<T>
#include "./types.hpp"                     // DScalar
// re_std
#include "../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint32_t


NS_DJINTERP
NS_UI

// DAxisKind
//   enum: whether an axis spans a continuous range or a discrete set of
// ordinal values.
enum class DAxisKind
{
    continuous,
    discrete
};

// DAxis
//   struct: one dimension of the state space.  For a `continuous` axis the
// span is the closed interval [min, max]; for a `discrete` axis the values are
// the entries of `labels` (and `min` / `max` are unused).  `name` labels the
// axis in the UI.
struct DAxis
{
    std::string              name;
    DAxisKind                kind = DAxisKind::continuous;
    DScalar                  min  = 0.0;
    DScalar                  max  = 1.0;
    std::vector<std::string> labels;

    /**
     * @brief Says how many labels a discrete axis has.
     *
     * @return how many.
     */
    D_NODISCARD
    std::size_t count() const
    {
        return labels.size();
    }
};

// DCellAddress
//   struct: identifies one cell of the multi-resolution grid: the LOD `level`
// (0 = the single root cell) and the per-axis `indices` of the cell within
// that level.  `indices.size()` equals the number of axes.
struct DCellAddress
{
    re_std::uint32_t         level = 0;
    std::vector<std::size_t> indices;
};

// DPathNode
//   struct: a single vertex of an optimum path — its position in the
// n-dimensional state space (`coords`, one per axis) and an optional scalar
// metric carried at that vertex.
struct DPathNode
{
    std::vector<DScalar> coords;
    DMaybe<DScalar>       value;
};

// DPath
//   struct: an ordered sequence of vertices describing one optimum path
// through the state space at a single frame.
struct DPath
{
    std::vector<DPathNode> nodes;
};

// DStateSource
//   class: the abstract, UI-framework-agnostic provider of everything a
// visualization reads — the axes that define the space, the number of frames
// over time, the optimum path at each frame, and the scalar metric at any
// cell.  Frontends and lenses depend only on this interface, never on a
// concrete data store.
class DStateSource
{
public:
    virtual
    ~DStateSource() = default;

    /**
     * @brief Says how many axes the space has.
     *
     * @return how many.
     */
    D_NODISCARD virtual
    std::size_t axis_count() const = 0;

    /**
     * @brief Says how many frames there are.
     *
     * @return how many.
     */
    D_NODISCARD virtual
    std::size_t frame_count() const = 0;

    /**
     * @brief An axis, by its index.
     *
     * @param[in] _index  the index, from 0.
     * @return the axis.
     */
    D_NODISCARD virtual
    const DAxis& axis_at(
        std::size_t _index
    ) const = 0;

    /**
     * @brief The scalar metric at a cell, at a frame.
     *
     * @param[in] _cell   the cell.
     * @param[in] _frame  the frame, from 0 to `frame_count() - 1`.
     * @return the metric, or nothing where the source has none for the cell.
     */
    D_NODISCARD virtual
    DMaybe<DScalar> value_at(
        const DCellAddress& _cell,
        std::size_t         _frame
    ) const = 0;

    /**
     * @brief The optimum path at a frame.
     *
     * @param[in] _frame  the frame, from 0.
     * @return the path.
     */
    D_NODISCARD virtual
    const DPath& current_path(
        std::size_t _frame
    ) const = 0;
};

// DInMemoryStateSource
//   class: a simple `DStateSource` backed by stored axes and per-frame paths,
// with cell values supplied on demand by a caller-provided function.  Suitable
// for small problems and for driving the module from already-materialised
// data; large or streaming sources should implement `DStateSource` directly.
// (Per the style guide these bodies would normally move to a .cpp; they are
// inlined here to keep the phase 1 core header-only.)
class DInMemoryStateSource : public DStateSource
{
public:
    // value_fn
    //   type: the on-demand value provider — maps a cell address and frame
    // index to an optional scalar metric.
    using value_fn =
        std::function<DMaybe<DScalar>(const DCellAddress&, std::size_t)>;

    /**
     * @brief A source over stored axes and per-frame paths, with each cell's
     *        value from a function.
     *
     * @param[in] _axes    the axes, taken.
     * @param[in] _frames  the optimum path at each frame, taken.
     * @param[in] _values  what gives a cell's value at a frame, taken; empty
     *                     for none.
     */
    DInMemoryStateSource(
        std::vector<DAxis> _axes,
        std::vector<DPath> _frames,
        value_fn           _values
    )
        : m_axes(static_cast<std::vector<DAxis>&&>(_axes)),
          m_frames(static_cast<std::vector<DPath>&&>(_frames)),
          m_values(static_cast<value_fn&&>(_values))
    {}

    /**
     * @brief Says how many axes are stored (DStateSource).
     *
     * @return how many.
     */
    D_NODISCARD
    std::size_t axis_count() const override
    {
        return m_axes.size();
    }

    /**
     * @brief Says how many frames are stored (DStateSource).
     *
     * @return how many.
     */
    D_NODISCARD
    std::size_t frame_count() const override
    {
        return m_frames.size();
    }

    /**
     * @brief A stored axis, by its index (DStateSource); the index is not
     *        checked.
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
     * @brief The metric stored at a cell, at a frame (DStateSource); the frame
     *        is not checked.
     *
     * @param[in] _cell   the cell.
     * @param[in] _frame  the frame.
     * @return the metric, or nothing where none is stored for the cell.
     */
    D_NODISCARD
    DMaybe<DScalar> value_at(
        const DCellAddress& _cell,
        std::size_t         _frame
    ) const override
    {
        // with no provider there is no value to report
        if (!m_values)
        {
            return nothing<DScalar>();
        }

        return m_values(_cell,
                        _frame);
    }

    /**
     * @brief The path stored for a frame (DStateSource); the frame is not
     *        checked.
     *
     * @param[in] _frame  the frame.
     * @return the path.
     */
    D_NODISCARD
    const DPath& current_path(
        std::size_t _frame
    ) const override
    {
        return m_frames[_frame];
    }

private:
    std::vector<DAxis> m_axes;
    std::vector<DPath> m_frames;
    value_fn           m_values;
};

NS_END  // ui
NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_TOOLS_UI_STATE_HPP
