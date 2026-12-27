/*******************************************************************************
* djinterp [render]                                                   path2d.hpp
*
* Paths of the plane, as a value: c/path2d.h's, which does all of the work.
*   A DPath2D is a dj_path2d that frees itself, copies itself and is drawn in
* one expression. It has no field of its own, so it is given wherever the C face
* asks for a path. What each function means is described there.
*   Memory that runs out does not throw: the path is lost, as the C face has it,
* and whole() says so once for everything drawn.
*
* HOW TO USE
* ----------
*     DPath2D leaf;
*
*     leaf.move_to(0.0, 0.0)
*         .cubic_to(10.0, -20.0, 40.0, -20.0, 50.0, 0.0)
*         .close();
*
*     DPath2D edge = leaf.outline(DStroke2D(2.0));
*     std::string data = leaf.svg();
*
* OPTIONS
* -------
*   DStroke2D, for outline and dash, in path2d_options.hpp, which this includes.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++11 it is empty; what uses it
* links the module's C side.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/render/cpp/path2d.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  PATHS
    -----
    1.  The type
         1.  DPath2D
    2.  Exchange
         1.  swap
*/

#ifndef DJINTERP_RENDER_PATH2D_HPP
#define DJINTERP_RENDER_PATH2D_HPP 1

// a CPP11 module: below its floor this file is empty, rather than an error
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../../../cpp/djinterp.hpp"  // framework root
#include "../c/path2d.h"              // dj_path2d
#include "../c/path2d_shapes.h"       // d_path2d_add_course
#include "./affine2d.hpp"             // DAffine2D
#include "./path2d_options.hpp"       // DStroke2D
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"                   // re_std::uint32_t
#include "../../../../re_std/cpp/string_view/string_view_typedefs.hpp"  // re_std::string_view
// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
#include <utility>  // std::swap
#include <vector>   // std::vector


NS_DJINTERP
namespace render2d
{


//==============================================================================
// 1.  PATHS
//==============================================================================

// 1.1    The type
//------------------------------------------------------------------------------
// 1.1.1
// DPath2D
//   class: a path that owns its memory: the C one, freed when it goes. Moving
// one leaves the other empty and ready for use.
class DPath2D : public ::dj_path2d
{
public:
    /**
     * @brief Makes an empty path, which holds no memory.
     */
    DPath2D() D_NOEXCEPT
    {
        ::d_path2d_init(this);
    }

    /**
     * @brief Copies a path, the C face's or another's.
     *
     * @param[in] _other  the other; one that is lost makes this one so.
     */
    DPath2D(
        const ::dj_path2d& _other
    )
    {
        ::d_path2d_init(this);
        ::d_path2d_add_path(this,
                            &_other,
                            nullptr);
    }

    /**
     * @brief Copies a path.
     *
     * @param[in] _other  the other; one that is lost makes this one so.
     */
    DPath2D(
        const DPath2D& _other
    )
    {
        ::d_path2d_init(this);
        ::d_path2d_add_path(this,
                            &_other,
                            nullptr);
    }

    /**
     * @brief Takes another path's memory, leaving it empty.
     *
     * @param[in,out] _other  the other.
     */
    DPath2D(
        DPath2D&& _other
    ) D_NOEXCEPT
    {
        ::d_path2d_init(this);
        swap(_other);
    }

    /**
     * @brief Frees the path.
     */
    ~DPath2D()
    {
        ::d_path2d_release(this);
    }

    /**
     * @brief Takes another path: a copy of it, or, where it is given up, the
     *        path itself.
     *
     * @param[in] _other  the other.
     * @return this path.
     */
    DPath2D& operator=(
        DPath2D _other
    ) D_NOEXCEPT
    {
        swap(_other);

        return *this;
    }

    /**
     * @brief Exchanges two paths.
     *
     * @param[in,out] _other  the other.
     */
    void swap(
        DPath2D& _other
    ) D_NOEXCEPT
    {
        std::swap(static_cast< ::dj_path2d&>(*this),
                  static_cast< ::dj_path2d&>(_other));

        return;
    }

    // ---- drawing ------------------------------------------------------------

    /**
     * @brief Begins a part.
     *
     * @param[in] _x  where, across
     * @param[in] _y  where, down
     * @return this path.
     */
    DPath2D& move_to(
        double _x,
        double _y
    )
    {
        ::d_path2d_move_to(this,
                           _x,
                           _y);

        return *this;
    }

    /**
     * @brief Draws a straight line.
     *
     * @param[in] _x  where it ends, across.
     * @param[in] _y  where it ends, down.
     * @return this path.
     */
    DPath2D& line_to(
        double _x,
        double _y
    )
    {
        ::d_path2d_line_to(this,
                           _x,
                           _y);

        return *this;
    }

    /**
     * @brief Draws a quadratic curve.
     *
     * @param[in] _x1  the point that draws it, across.
     * @param[in] _y1  the point that draws it, down.
     * @param[in] _x   where it ends, across.
     * @param[in] _y   where it ends, down.
     * @return this path.
     */
    DPath2D& quad_to(
        double _x1,
        double _y1,
        double _x,
        double _y
    )
    {
        ::d_path2d_quad_to(this,
                           _x1,
                           _y1,
                           _x,
                           _y);

        return *this;
    }

    /**
     * @brief Draws a cubic curve.
     *
     * @param[in] _x1  the point it leaves toward, across.
     * @param[in] _y1  the point it leaves toward, down.
     * @param[in] _x2  the point it arrives from, across.
     * @param[in] _y2  the point it arrives from, down.
     * @param[in] _x   where it ends, across.
     * @param[in] _y   where it ends, down.
     * @return this path.
     */
    DPath2D& cubic_to(
        double _x1,
        double _y1,
        double _x2,
        double _y2,
        double _x,
        double _y
    )
    {
        ::d_path2d_cubic_to(this,
                            _x1,
                            _y1,
                            _x2,
                            _y2,
                            _x,
                            _y);

        return *this;
    }

    /**
     * @brief Draws an arc of an ellipse, as SVG's A does.
     *
     * @param[in] _rx        the ellipse's radius along itself.
     * @param[in] _ry        its radius across.
     * @param[in] _rotation  how far it is turned, in radians.
     * @param[in] _large     the arc longer than half way round.
     * @param[in] _sweep     the arc that turns clockwise as it is seen.
     * @param[in] _x         where it ends, across.
     * @param[in] _y         where it ends, down.
     * @return this path.
     */
    DPath2D& arc_to(
        double _rx,
        double _ry,
        double _rotation,
        bool   _large,
        bool   _sweep,
        double _x,
        double _y
    )
    {
        ::d_path2d_arc_to(this,
                          _rx,
                          _ry,
                          _rotation,
                          _large,
                          _sweep,
                          _x,
                          _y);

        return *this;
    }

    /**
     * @brief Closes the part being drawn.
     *
     * @return this path.
     */
    DPath2D& close()
    {
        ::d_path2d_close(this);

        return *this;
    }

    /**
     * @brief Adds a box, clockwise.
     *
     * @param[in] _box  the box.
     * @return this path.
     */
    DPath2D& rect(
        ::dj_rect2d _box
    )
    {
        ::d_path2d_add_rect(this,
                            _box);

        return *this;
    }

    /**
     * @brief Adds a box with round corners, clockwise.
     *
     * @param[in] _box     the box.
     * @param[in] _radius  every corner's radius.
     * @return this path.
     */
    DPath2D& round_rect(
        ::dj_rect2d _box,
        double      _radius
    )
    {
        const double radii[4] = { _radius, _radius, _radius, _radius };

        ::d_path2d_add_round_rect(this,
                                  _box,
                                  radii);

        return *this;
    }

    /**
     * @brief Adds a box whose corners are each as round as they are given.
     *
     * @param[in] _box    the box.
     * @param[in] _radii  the corners' radii, the near one's first, then
     *                    clockwise.
     * @return this path.
     */
    DPath2D& round_rect(
        ::dj_rect2d _box,
        const double (&_radii)[4]
    )
    {
        ::d_path2d_add_round_rect(this,
                                  _box,
                                  _radii);

        return *this;
    }

    /**
     * @brief Adds an ellipse, clockwise from its rightmost point.
     *
     * @param[in] _x   its middle, across.
     * @param[in] _y   its middle, down.
     * @param[in] _rx  its radius across.
     * @param[in] _ry  its radius down.
     * @return this path.
     */
    DPath2D& ellipse(
        double _x,
        double _y,
        double _rx,
        double _ry
    )
    {
        ::d_path2d_add_ellipse(this,
                               _x,
                               _y,
                               _rx,
                               _ry);

        return *this;
    }

    /**
     * @brief Adds a circle.
     *
     * @param[in] _x       its middle, across.
     * @param[in] _y       its middle, down.
     * @param[in] _radius  its radius.
     * @return this path.
     */
    DPath2D& circle(
        double _x,
        double _y,
        double _radius
    )
    {
        ::d_path2d_add_ellipse(this,
                               _x,
                               _y,
                               _radius,
                               _radius);

        return *this;
    }

    /**
     * @brief Adds an arc of a circle.
     *
     * @param[in] _x       the circle's middle, across.
     * @param[in] _y       the circle's middle, down.
     * @param[in] _radius  its radius.
     * @param[in] _from    the angle it begins at, in radians.
     * @param[in] _by      how far round it goes.
     * @param[in] _joined  whether a line is drawn to where it begins.
     * @return this path.
     */
    DPath2D& arc(
        double _x,
        double _y,
        double _radius,
        double _from,
        double _by,
        bool   _joined = false
    )
    {
        ::d_path2d_add_arc(this,
                           _x,
                           _y,
                           _radius,
                           _from,
                           _by,
                           _joined);

        return *this;
    }

    /**
     * @brief Adds straight lines through points.
     *
     * @param[in] _points  the points.
     * @param[in] _closed  whether to close them.
     * @return this path.
     */
    DPath2D& polyline(
        const std::vector< ::dj_point2d>& _points,
        bool                              _closed = false
    )
    {
        ::d_path2d_add_polyline(this,
                                _points.data(),
                                _points.size(),
                                _closed);

        return *this;
    }

    /**
     * @brief Adds a copy of another path.
     *
     * @param[in] _other  the other; not this one.
     * @return this path.
     */
    DPath2D& path(
        const ::dj_path2d& _other
    )
    {
        ::d_path2d_add_path(this,
                            &_other,
                            nullptr);

        return *this;
    }

    /**
     * @brief Adds a copy of another path, moved.
     *
     * @param[in] _other  the other; not this one.
     * @param[in] _by     where the copy goes.
     * @return this path.
     */
    DPath2D& path(
        const ::dj_path2d&   _other,
        const ::dj_affine2d& _by
    )
    {
        ::d_path2d_add_path(this,
                            &_other,
                            &_by);

        return *this;
    }

    /**
     * @brief Transforms everything drawn so far.
     *
     * @param[in] _by  the transform.
     * @return this path.
     */
    DPath2D& transform(
        const ::dj_affine2d& _by
    )
    {
        ::d_path2d_transform(this,
                             &_by);

        return *this;
    }

    /**
     * @brief Empties the path, keeping its memory.
     *
     * @return this path.
     */
    DPath2D& clear() D_NOEXCEPT
    {
        ::d_path2d_clear(this);

        return *this;
    }

    // ---- measuring ----------------------------------------------------------

    /**
     * @brief Whether nothing is drawn.
     *
     * @return `true` if so.
     */
    D_NODISCARD
    bool empty() const D_NOEXCEPT
    {
        return (verb_count == 0u);
    }

    /**
     * @brief Whether everything drawn is there.
     *
     * @return `true` if so; `false` where memory ran out.
     */
    D_NODISCARD
    bool whole() const D_NOEXCEPT
    {
        return ::d_path2d_is_whole(this);
    }

    /**
     * @brief The least box that holds the path.
     *
     * @return the box; one that holds nothing for a path that draws nothing.
     */
    D_NODISCARD
    ::dj_rect2d bounds() const D_NOEXCEPT
    {
        return ::d_path2d_bounds(this);
    }

    /**
     * @brief Whether the path encloses a point.
     *
     * @param[in] _x          the point's x.
     * @param[in] _y          the point's y.
     * @param[in] _rule       what a path that crosses itself encloses.
     * @param[in] _tolerance  how far from a curve its lines may stray.
     * @return `true` if so.
     */
    D_NODISCARD
    bool contains(
        double           _x,
        double           _y,
        ::dj_path2d_rule _rule      = D_PATH2D_NONZERO,
        double           _tolerance = 0.1
    ) const D_NOEXCEPT
    {
        return ::d_path2d_contains(this,
                                   _x,
                                   _y,
                                   _rule,
                                   _tolerance);
    }

    /**
     * @brief How far a point is from the nearest place on the path.
     *
     * @param[in] _x          the point's x.
     * @param[in] _y          the point's y.
     * @param[in] _tolerance  how far from a curve its lines may stray.
     * @return the distance; HUGE_VAL for a path that draws nothing.
     */
    D_NODISCARD
    double distance(
        double _x,
        double _y,
        double _tolerance = 0.1
    ) const D_NOEXCEPT
    {
        return ::d_path2d_distance(this,
                                   _x,
                                   _y,
                                   _tolerance);
    }

    /**
     * @brief How long the path is.
     *
     * @param[in] _tolerance  how far from a curve its lines may stray.
     * @return the length.
     */
    D_NODISCARD
    double length(
        double _tolerance = 0.1
    ) const D_NOEXCEPT
    {
        return ::d_path2d_length(this,
                                 _tolerance);
    }

    /**
     * @brief Finds the place a way along the path.
     *
     * @param[in]  _along      how far along.
     * @param[out] _at         receives the place.
     * @param[out] _angle      receives the angle the path runs at there; may be
     *                         null.
     * @param[in]  _tolerance  how far from a curve its lines may stray.
     * @return `true`, or `false` for a path that draws nothing.
     */
    bool point_at(
        double        _along,
        ::dj_point2d& _at,
        double*       _angle     = nullptr,
        double        _tolerance = 0.1
    ) const D_NOEXCEPT
    {
        return ::d_path2d_point_at(this,
                                   _along,
                                   _tolerance,
                                   &_at,
                                   _angle);
    }

    // ---- shapes of data (path2d_shapes.h)
    // ------------------------------------

    /**
     * @brief Goes on through some points, each past the one before to one side.
     *
     * @param[in] _points  the points, the first where the path is.
     * @param[in] _count   how many.
     * @param[in] _course  how it goes from one to the next.
     * @return this path.
     */
    DPath2D& add_course(
        const ::dj_point2d* _points,
        std::size_t         _count,
        ::dj_path2d_course  _course = D_PATH2D_COURSE_STRAIGHT
    )
    {
        ::d_path2d_add_course(this,
                              _points,
                              _count,
                              _course);

        return *this;
    }

    /**
     * @brief Goes on in a curve that leaves along a way and arrives along it.
     *
     * @param[in] _a      where it begins, and the path is.
     * @param[in] _b      where it ends.
     * @param[in] _way    the way, one long.
     * @param[in] _share  how long its handles are, as a part of how far ahead
     *                    its end is.
     * @param[in] _least  how long they are at least.
     * @return this path.
     */
    DPath2D& add_flow(
        const ::dj_point2d& _a,
        const ::dj_point2d& _b,
        const ::dj_point2d& _way,
        double              _share = 0.5,
        double              _least = 0.0
    )
    {
        ::d_path2d_add_flow(this,
                            _a,
                            _b,
                            _way,
                            _share,
                            _least);

        return *this;
    }

    /**
     * @brief Goes on in a line that turns twice, its corners a little round.
     *
     * @param[in] _a       where it begins, and the path is.
     * @param[in] _b       where it ends.
     * @param[in] _across  whether it goes across first, not down.
     * @param[in] _round   how round its corners are.
     * @return this path.
     */
    DPath2D& add_elbow(
        const ::dj_point2d& _a,
        const ::dj_point2d& _b,
        bool                _across,
        double              _round  = 0.0
    )
    {
        ::d_path2d_add_elbow(this,
                             _a,
                             _b,
                             _across,
                             _round);

        return *this;
    }

    /**
     * @brief Adds the barbs of an arrow, to be drawn as a line.
     *
     * @param[in] _tip     where it points to.
     * @param[in] _way     the way it points.
     * @param[in] _length  how long they are.
     * @param[in] _angle   how far each is from the arrow's line, in radians.
     * @return this path.
     */
    DPath2D& add_barbs(
        const ::dj_point2d& _tip,
        const ::dj_point2d& _way,
        double              _length,
        double              _angle  = 0.5
    )
    {
        ::d_path2d_add_barbs(this,
                             _tip,
                             _way,
                             _length,
                             _angle);

        return *this;
    }

    /**
     * @brief Adds a part of a ring, or of a disc.
     *
     * @param[in] _x       the ring's middle.
     * @param[in] _y       the ring's middle.
     * @param[in] _radius  how far out it goes.
     * @param[in] _inner   how far out it begins; 0 for a part of a disc.
     * @param[in] _from    where it begins: 0 is to the right, and angles grow
     *                     clockwise as they are seen.
     * @param[in] _by      how far round it goes, above 0, in radians.
     * @param[in] _apart   how much is between it and the parts beside it.
     * @return this path.
     */
    DPath2D& add_sector(
        double _x,
        double _y,
        double _radius,
        double _inner,
        double _from,
        double _by,
        double _apart  = 0.0
    )
    {
        ::d_path2d_add_sector(this,
                              _x,
                              _y,
                              _radius,
                              _inner,
                              _from,
                              _by,
                              _apart);

        return *this;
    }

    /**
     * @brief Adds a symbol about a point.
     *
     * @param[in] _symbol  which; one past the last is the first again.
     * @param[in] _x       the point.
     * @param[in] _y       the point.
     * @param[in] _radius  how large: as large as a circle of this radius.
     * @return this path.
     */
    DPath2D& add_symbol(
        re_std::uint32_t _symbol,
        double           _x,
        double           _y,
        double           _radius
    )
    {
        ::d_path2d_add_symbol(this,
                              _symbol,
                              _x,
                              _y,
                              _radius);

        return *this;
    }

    /**
     * @brief Adds the outline of some points as a band would lie about them.
     *
     * @param[in] _points  the points, in any order.
     * @param[in] _count   how many.
     * @return this path.
     */
    DPath2D& add_hull(
        const ::dj_point2d* _points,
        std::size_t         _count
    )
    {
        (void)::d_path2d_add_hull(this,
                                  _points,
                                  _count);

        return *this;
    }

    // ---- others made of it --------------------------------------------------

    /**
     * @brief The path in straight lines.
     *
     * @param[in] _tolerance  how far from a curve its lines may stray.
     * @return the lines; whole() says whether all of them.
     */
    D_NODISCARD
    DPath2D flatten(
        double _tolerance = 0.1
    ) const
    {
        DPath2D made;

        (void)::d_path2d_flatten(this,
                                 _tolerance,
                                 &made);

        return made;
    }

    /**
     * @brief The path in dashes.
     *
     * @param[in] _pen        whose dashes.
     * @param[in] _tolerance  how far from a curve its lines may stray.
     * @return the dashes, each a part.
     */
    D_NODISCARD
    DPath2D dash(
        const ::dj_path2d_stroke& _pen,
        double                    _tolerance = 0.1
    ) const
    {
        DPath2D made;

        (void)::d_path2d_dash(this,
                              &_pen,
                              _tolerance,
                              &made);

        return made;
    }

    /**
     * @brief The shape a pen leaves along the path.
     *
     * @param[in] _pen        the pen.
     * @param[in] _tolerance  how far from a curve its lines may stray.
     * @return the shape, to be filled by the nonzero rule.
     */
    D_NODISCARD
    DPath2D outline(
        const ::dj_path2d_stroke& _pen,
        double                    _tolerance = 0.1
    ) const
    {
        DPath2D made;

        (void)::d_path2d_outline(this,
                                 &_pen,
                                 _tolerance,
                                 &made);

        return made;
    }

    // ---- as text ------------------------------------------------------------

    /**
     * @brief Adds what SVG path data draws.
     *
     * @param[in] _data  the data.
     * @return `true`; `false` where the data has an error, what comes before it
     *         drawn, or without memory.
     */
    bool read_svg(
        re_std::string_view _data
    )
    {
        return ::d_path2d_read_svg(_data.data(),
                                   _data.size(),
                                   this);
    }

    /**
     * @brief The path as SVG path data.
     *
     * @param[in] _places  the most decimals a number has.
     * @return the data.
     */
    D_NODISCARD
    std::string svg(
        int _places = 3
    ) const
    {
        std::string text(::d_path2d_write_svg(this,
                                              _places,
                                              nullptr,
                                              0u),
                         '\0');

        // a string has room for the end it is written with
        if (!text.empty())
        {
            (void)::d_path2d_write_svg(this,
                                       _places,
                                       &text[0],
                                       text.size() + 1u);
        }

        return text;
    }
};

// 1.2    Exchange
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief Exchanges two paths.
 *
 * @param[in,out] _a  one path.
 * @param[in,out] _b  the other.
 */
inline
void
swap(
    DPath2D& _a,
    DPath2D& _b
) D_NOEXCEPT
{
    _a.swap(_b);

    return;
}

}  // namespace render2d
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_RENDER_PATH2D_HPP
