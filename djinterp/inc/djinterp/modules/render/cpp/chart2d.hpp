/*******************************************************************************
* djinterp [render]                                                  chart2d.hpp
*
* Runs of numbers along the same places, and all that is about them in a
* picture: c/chart2d.h's.
*   A DChart2D is a dj_chart2d with nothing added, of a program's own rows of C
* runs, names and numbers, which outlive it: a DChart2DRun is a C run, begun
* with what it needs, and goes into the rows as it is.
*
* HOW TO USE
* ----------
*     std::vector<double>            north = { 3.0, 4.5, NAN, 6.0 };
*     std::vector<const char*>       names = { "Q1", "Q2", "Q3", "Q4" };
*     std::vector< ::dj_chart2d_run> runs;
*     DChart2D                       chart(look, { 20.0, 20.0, 620.0, 340.0 });
*     DBars2D                        bars;
*
*     runs.push_back(DChart2DRun("North", look.hue(0u), north.data()));
*     chart.called("Sales").of(runs).over(names);
*
*     if (bars.lay(chart))
*     {
*         bars.draw(scene);
*     }
*
* OPTIONS
* -------
*   DChart2DOptions, in chart2d_options.hpp.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++11 it is empty; what uses it
* links the module's C side.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/render/cpp/chart2d.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  A CHART
    -------
    1.  The types
         1.  DChart2DRun
         2.  DChart2D
*/

#ifndef DJINTERP_RENDER_CHART2D_HPP
#define DJINTERP_RENDER_CHART2D_HPP 1

// a CPP11 module: below its floor this file is empty, rather than an error
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../../../cpp/djinterp.hpp"  // framework root
#include "../c/chart2d.h"             // dj_chart2d
#include "../c/look2d.h"              // dj_look2d
#include "./chart2d_options.hpp"      // DChart2DOptions
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint32_t
// std
#include <cstddef>  // NULL
#include <string>  // std::string
#include <utility>  // std::swap
#include <vector>  // std::vector


NS_DJINTERP
namespace render2d
{


//==============================================================================
// 1.  A CHART
//==============================================================================

// 1.1    The types
//------------------------------------------------------------------------------
// 1.1.1
// DChart2DRun
//   struct: a run of numbers: the C one, begun with nothing but those.
struct DChart2DRun : public ::dj_chart2d_run
{
    /**
     * @brief Makes a run.
     *
     * @param[in] _label   what it is called, which outlives the chart.
     * @param[in] _paint   its colour.
     * @param[in] _values  its numbers, one for each place, which do too.
     */
    DChart2DRun(
        const char*               _label,
        const ::dj_scene2d_paint& _paint,
        const double*             _values
    ) D_NOEXCEPT
        : ::dj_chart2d_run(::d_chart2d_run_of(_label,
                                                _paint,
                                                _values))
    {}

    /**
     * @brief Says what it is called in a scene, and its marks.
     *
     * @param[in] _ref   what all of it is.
     * @param[in] _refs  what the mark at each place is; NULL for nothing.
     * @return this run.
     */
    DChart2DRun& name(
        re_std::uint32_t        _ref,
        const re_std::uint32_t* _refs = NULL
    ) D_NOEXCEPT
    {
        ref  = _ref;
        refs = _refs;

        return *this;
    }

    /**
     * @brief Says where it has no place at all, which a line goes on over.
     *
     * @param[in] _there  whether it has each.
     * @return this run.
     */
    DChart2DRun& at(
        const bool* _there
    ) D_NOEXCEPT
    {
        there = _there;

        return *this;
    }

    /**
     * @brief Says how its numbers are written, where that is not as their axis
     *        has them.
     *
     * @param[in] _format  it, which outlives the chart.
     * @return this run.
     */
    DChart2DRun& written(
        const ::dj_number_text& _format
    ) D_NOEXCEPT
    {
        format = &_format;

        return *this;
    }
};

// 1.1.2
// DChart2D
//   class: a chart: the C one, which frees what is found of its runs.
class DChart2D : public ::dj_chart2d
{
public:
    /**
     * @brief Begins a chart with nothing in it.
     *
     * @param[in] _look     what it looks like, which is copied.
     * @param[in] _whole    all the room there is for it.
     * @param[in] _options  what is chosen.
     */
    DChart2D(
        const ::dj_look2d&          _look,
        const ::dj_rect2d&          _whole,
        const ::dj_chart2d_options& _options = DChart2DOptions()
    ) D_NOEXCEPT
    {
        ::d_chart2d_init(this,
                         &_look,
                         _whole,
                         &_options);
    }

    DChart2D(const DChart2D&)            = delete;
    DChart2D& operator=(const DChart2D&) = delete;

    /**
     * @brief Takes what another chart found, leaving it with its rows alone.
     *
     * @param[in,out] _other  the other.
     */
    DChart2D(
        DChart2D&& _other
    ) D_NOEXCEPT
        : ::dj_chart2d(static_cast<const ::dj_chart2d&>(_other))
    {
        _other.room = NULL;
    }

    /**
     * @brief Frees the chart; its rows stay.
     */
    ~DChart2D()
    {
        ::d_chart2d_release(this);
    }

    /**
     * @brief Takes what another chart found, giving it this one's.
     *
     * @param[in,out] _other  the other.
     * @return this chart.
     */
    DChart2D& operator=(
        DChart2D&& _other
    ) D_NOEXCEPT
    {
        swap(_other);

        return *this;
    }

    /**
     * @brief Exchanges two charts.
     *
     * @param[in,out] _other  the other.
     */
    void swap(
        DChart2D& _other
    ) D_NOEXCEPT
    {
        std::swap(static_cast< ::dj_chart2d&>(*this),
                  static_cast< ::dj_chart2d&>(_other));

        return;
    }

    /**
     * @brief Says what it is called.
     *
     * @param[in] _title  its title, which outlives it.
     * @param[in] _about  what is said under it, which does too.
     * @return this chart.
     */
    DChart2D& called(
        const char* _title,
        const char* _about = ""
    ) D_NOEXCEPT
    {
        title = _title;
        about = _about;

        return *this;
    }

    /**
     * @brief Gives it its runs.
     *
     * @param[in,out] _runs  the runs, which outlive it and are not added to
     *                       while it is there.
     * @return this chart.
     */
    DChart2D& of(
        std::vector< ::dj_chart2d_run>& _runs
    ) D_NOEXCEPT
    {
        runs      = _runs.data();
        run_count = static_cast<re_std::uint32_t>(_runs.size());

        return *this;
    }

    /**
     * @brief Gives it the names of its places.
     *
     * @param[in] _names  the names, likewise.
     * @return this chart.
     */
    DChart2D& over(
        const std::vector<const char*>& _names
    ) D_NOEXCEPT
    {
        names       = _names.data();
        places      = NULL;
        place_count = static_cast<re_std::uint32_t>(_names.size());

        return *this;
    }

    /**
     * @brief Gives it the numbers its places are at.
     *
     * @param[in] _places  the numbers, likewise.
     * @return this chart.
     */
    DChart2D& over(
        const std::vector<double>& _places
    ) D_NOEXCEPT
    {
        names       = NULL;
        places      = _places.data();
        place_count = static_cast<re_std::uint32_t>(_places.size());

        return *this;
    }

    /**
     * @brief Gives it lines at numbers.
     *
     * @param[in] _rules  the lines, likewise.
     * @return this chart.
     */
    DChart2D& ruled(
        const std::vector< ::dj_chart2d_rule>& _rules
    ) D_NOEXCEPT
    {
        rules      = _rules.data();
        rule_count = static_cast<re_std::uint32_t>(_rules.size());

        return *this;
    }

    /**
     * @brief Finds an order of the places: by what all the runs have there, the
     *        most first, or by their names.
     *
     * @param[in] _by_name  whether by their names.
     * @return a place for each, the first one's first; none without memory.
     */
    D_NODISCARD
    std::vector<re_std::uint32_t> rank(
        bool _by_name = false
    ) const
    {
        std::vector<re_std::uint32_t> order(place_count);

        if ( (place_count > 0u) &&
             (!::d_chart2d_rank(this,
                                _by_name,
                                order.data())) )
        {
            order.clear();
        }

        return order;
    }

    /**
     * @brief Writes a number in a few letters, as it is beside a mark.
     *
     * @param[in] _value  the number.
     * @return the text.
     */
    D_NODISCARD
    std::string write(
        double _value
    ) const
    {
        char              text[D_NUMBER_TEXT_MAX];  // filled before it is read
        const std::size_t size = ::d_chart2d_write(this,
                                                   &out.format,
                                                   _value,
                                                   text);

        return std::string(text,
                           size);
    }
};

static_assert(sizeof(DChart2DRun) == sizeof( ::dj_chart2d_run),
              "a DChart2DRun is the C struct and adds nothing to it");
static_assert(sizeof(DChart2D) == sizeof( ::dj_chart2d),
              "a DChart2D is the C struct and adds nothing to it");

}  // namespace render2d
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_RENDER_CHART2D_HPP
