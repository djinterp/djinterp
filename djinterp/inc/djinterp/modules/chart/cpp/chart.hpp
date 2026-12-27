/*******************************************************************************
* djinterp [chart]                                                     chart.hpp
*
* A chart of any data: c/chart.h's, which frees itself, and is told what it is
* in a row of calls. A layer is told what it is drawn by the same way, each
* channel by a column, or by what is the same in every row.
*
* HOW TO USE
* ----------
*     render2d::DScene2D scene;  // render/cpp/scene2d.hpp
*     chart::DChart      sales_chart;
*
*     sales_chart.titled("Sales", "by region, 2026").sized(720.0, 420.0);
*     sales_chart.add(sales, ::d_chart_boxes())
*                .x("region").y("units").color("year").beside("year");
*     sales_chart.add(sales, ::d_chart_rules())
*                .y(100.0).color(chart::DChartBy::name("Target"));
*
*     if (!sales_chart.picture(scene))
*     {
*         std::cerr << sales_chart.fault.text << '\n';
*     }
*
* OPTIONS
* -------
*   A DChart's fields: its options, and its scales by scale().
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++11 it is empty; what uses it
* links the module's C side.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/chart/cpp/chart.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  A LAYER
    -------
    1.  What it is drawn by
         1.  DChartBy
    2.  The type
         1.  DChartLayer
2.  A CHART
    -------
    1.  What is in it
         1.  DChartPicked
    2.  The type
         1.  DChart
*/

#ifndef DJINTERP_CHART_HPP
#define DJINTERP_CHART_HPP 1

// a CPP11 module: below its floor this file is empty, rather than an error
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../../../c/util/color/color_rgb.h"  // dj_color_rgba_u8
#include "../../../cpp/djinterp.hpp"          // framework root
#include "../c/chart.h"                       // dj_chart
#include "./chart_frame.hpp"                  // DChartFrame
#include "./chart_step.hpp"                   // DChartStep
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint32_t
// std
#include <initializer_list>  // std::initializer_list
#include <string>            // std::string
#include <type_traits>       // std::enable_if, std::is_arithmetic
#include <utility>           // std::swap


NS_DJINTERP
namespace chart
{


//==============================================================================
// 1.  A LAYER
//==============================================================================

// 1.1    What it is drawn by
//------------------------------------------------------------------------------
// 1.1.1
// DChartBy
//   struct: what a channel is by: a column, a number, a name or a colour. The
// text is kept by the layer that is given it.
struct DChartBy : public ::dj_chart_bind_one
{
    /**
     * @brief By a column.
     *
     * @param[in] _column  what it is called; NULL for nothing.
     */
    DChartBy(
        const char* _column
    ) D_NOEXCEPT
        : ::dj_chart_bind_one(make((_column) ? D_CHART_BIND_COLUMN
                                             : D_CHART_BIND_NONE,
                                   _column,
                                   0.0))
    {}

    /**
     * @brief By a column.
     *
     * @param[in] _column  what it is called.
     */
    DChartBy(
        const std::string& _column
    ) D_NOEXCEPT
        : ::dj_chart_bind_one(make(D_CHART_BIND_COLUMN,
                                   _column.c_str(),
                                   0.0))
    {}

    /**
     * @brief By a number, the same in every row: a target, or how large all of
     *        them are.
     *
     * @param[in] _number  the number.
     */
    template<typename _Type,
             typename std::enable_if<std::is_arithmetic<_Type>::value,
                                     int>::type = 0>
    DChartBy(
        _Type _number
    ) D_NOEXCEPT
        : ::dj_chart_bind_one(make(D_CHART_BIND_NUMBER,
                                   NULL,
                                   static_cast<double>(_number)))
    {}

    /**
     * @brief By a colour, as it is.
     *
     * @param[in] _color  the colour.
     */
    DChartBy(
        const ::dj_color_rgba_u8& _color
    ) D_NOEXCEPT
        : ::dj_chart_bind_one(make(D_CHART_BIND_COLOR,
                                   NULL,
                                   0.0))
    {
        color = _color;
    }

    /**
     * @brief By a name, the same in every row, or by a text to be written.
     *
     * @param[in] _name  the name.
     * @return it.
     */
    D_NODISCARD
    static DChartBy name(
        const char* _name
    ) D_NOEXCEPT
    {
        DChartBy by(_name);

        by.kind = D_CHART_BIND_TEXT;

        return by;
    }

private:
    /**
     * @brief The C one, with nothing in it but what is said.
     *
     * @param[in] _kind    what it is by.
     * @param[in] _text    the column or the name; NULL for none.
     * @param[in] _number  the number.
     * @return it.
     */
    static ::dj_chart_bind_one make(
        ::dj_chart_bind_kind _kind,
        const char*          _text,
        double               _number
    ) D_NOEXCEPT
    {
        ::dj_chart_bind_one by;  // filled before it is read

        by.kind   = _kind;
        by.text   = _text;
        by.number = _number;
        by.color  = ::d_color_rgba_u8_from_rgb_hex(0u);

        return by;
    }
};

static_assert(sizeof(DChartBy) == sizeof( ::dj_chart_bind_one),
              "a DChartBy is the C struct and adds nothing to it");

// 1.2    The type
//------------------------------------------------------------------------------
// 1.2.1
// DChartLayer
//   class: a layer of a chart, which is the chart's: good as long as that is.
class DChartLayer
{
public:
    /**
     * @brief Takes one of a chart's.
     *
     * @param[in] _layer  it.
     */
    explicit
    DChartLayer(
        ::dj_chart_layer& _layer
    ) D_NOEXCEPT
        : m_layer(&_layer)
    {}

    /**
     * @brief The layer itself, for its mark to be changed.
     *
     * @return it.
     */
    D_NODISCARD
    ::dj_chart_layer& get() const D_NOEXCEPT
    {
        return *m_layer;
    }

    /**
     * @brief The mark its rows are drawn as, for what it looks like.
     *
     * @return it.
     */
    D_NODISCARD
    ::dj_chart_mark& mark() const D_NOEXCEPT
    {
        return m_layer->mark;
    }

    /**
     * @brief Does a step to its table first, after those there are.
     *
     * @param[in] _step  the step.
     * @return this layer.
     */
    DChartLayer& step(
        const ::dj_chart_step& _step
    )
    {
        ::d_chart_step(m_layer,
                       _step);

        return *this;
    }

    /**
     * @brief Says what a channel is by.
     *
     * @param[in] _channel  the channel: one of a program's own, or any.
     * @param[in] _by       a column, or what is the same in every row.
     * @return this layer.
     */
    DChartLayer& by(
        ::dj_chart_channel _channel,
        const DChartBy&    _by
    )
    {
        switch (_by.kind)
        {
            case D_CHART_BIND_NUMBER:
                ::d_chart_bind_number(m_layer,
                                      _channel,
                                      _by.number);

                break;

            case D_CHART_BIND_TEXT:
                ::d_chart_bind_text(m_layer,
                                    _channel,
                                    _by.text);

                break;

            case D_CHART_BIND_COLOR:
                ::d_chart_bind_color(m_layer,
                                     _by.color);

                break;

            case D_CHART_BIND_NONE:
            case D_CHART_BIND_COLUMN:
            default:
                ::d_chart_bind(m_layer,
                               _channel,
                               _by.text);

                break;
        }

        return *this;
    }

    /**
     * @brief Says where they are, to the right.
     *
     * @param[in] _by  a column, or what is the same in every row.
     * @return this layer.
     */
    DChartLayer& x(
        const DChartBy& _by
    )
    {
        return by(D_CHART_X,
                  _by);
    }

    /**
     * @brief Says where they end that begin at x.
     *
     * @param[in] _by  a column, or what is the same in every row.
     * @return this layer.
     */
    DChartLayer& x2(
        const DChartBy& _by
    )
    {
        return by(D_CHART_X2,
                  _by);
    }

    /**
     * @brief Says where they are, up.
     *
     * @param[in] _by  a column, or what is the same in every row.
     * @return this layer.
     */
    DChartLayer& y(
        const DChartBy& _by
    )
    {
        return by(D_CHART_Y,
                  _by);
    }

    /**
     * @brief Says where they end that begin at y.
     *
     * @param[in] _by  a column, or what is the same in every row.
     * @return this layer.
     */
    DChartLayer& y2(
        const DChartBy& _by
    )
    {
        return by(D_CHART_Y2,
                  _by);
    }

    /**
     * @brief Says what colour they are.
     *
     * @param[in] _by  a column, or what is the same in every row.
     * @return this layer.
     */
    DChartLayer& color(
        const DChartBy& _by
    )
    {
        return by(D_CHART_COLOR,
                  _by);
    }

    /**
     * @brief Says how large they are.
     *
     * @param[in] _by  a column, or what is the same in every row.
     * @return this layer.
     */
    DChartLayer& size(
        const DChartBy& _by
    )
    {
        return by(D_CHART_SIZE,
                  _by);
    }

    /**
     * @brief Says which symbol they are.
     *
     * @param[in] _by  a column, or what is the same in every row.
     * @return this layer.
     */
    DChartLayer& shape(
        const DChartBy& _by
    )
    {
        return by(D_CHART_SHAPE,
                  _by);
    }

    /**
     * @brief Says how solid they are.
     *
     * @param[in] _by  a column, or what is the same in every row.
     * @return this layer.
     */
    DChartLayer& opacity(
        const DChartBy& _by
    )
    {
        return by(D_CHART_OPACITY,
                  _by);
    }

    /**
     * @brief Says how wide their lines are.
     *
     * @param[in] _by  a column, or what is the same in every row.
     * @return this layer.
     */
    DChartLayer& width(
        const DChartBy& _by
    )
    {
        return by(D_CHART_WIDTH,
                  _by);
    }

    /**
     * @brief Says what is written.
     *
     * @param[in] _by  a column, or what is the same in every row.
     * @return this layer.
     */
    DChartLayer& text(
        const DChartBy& _by
    )
    {
        return by(D_CHART_TEXT,
                  _by);
    }

    /**
     * @brief Says what is side by side in the room of a name.
     *
     * @param[in] _by  a column, or what is the same in every row.
     * @return this layer.
     */
    DChartLayer& beside(
        const DChartBy& _by
    )
    {
        return by(D_CHART_BESIDE,
                  _by);
    }

    /**
     * @brief Says what belongs together.
     *
     * @param[in] _by  a column, or what is the same in every row.
     * @return this layer.
     */
    DChartLayer& group(
        const DChartBy& _by
    )
    {
        return by(D_CHART_GROUP,
                  _by);
    }

    /**
     * @brief Says in what order a line goes through them.
     *
     * @param[in] _by  a column, or what is the same in every row.
     * @return this layer.
     */
    DChartLayer& order(
        const DChartBy& _by
    )
    {
        return by(D_CHART_ORDER,
                  _by);
    }

private:
    ::dj_chart_layer* m_layer;
};


//==============================================================================
// 2.  A CHART
//==============================================================================

// 2.1    What is in it
//------------------------------------------------------------------------------
// 2.1.1
// DChartPicked
//   struct: which row of which layer a thing in a scene is.
struct DChartPicked
{
    bool             found;
    re_std::uint32_t layer;
    re_std::uint32_t row;
};

// 2.2    The type
//------------------------------------------------------------------------------
// 2.2.1
// DChart
//   class: a chart: the C one, which frees itself. The tables outlive it.
class DChart : public ::dj_chart
{
public:
    /**
     * @brief Begins with nothing in it.
     */
    DChart() D_NOEXCEPT
    {
        ::d_chart_init(this);
    }

    DChart(const DChart&)            = delete;
    DChart& operator=(const DChart&) = delete;

    /**
     * @brief Takes what another chart has, leaving it nothing.
     *
     * @param[in,out] _other  the other.
     */
    DChart(
        DChart&& _other
    ) D_NOEXCEPT
        : ::dj_chart(static_cast<const ::dj_chart&>(_other))
    {
        ::d_chart_init(&_other);
    }

    /**
     * @brief Frees the chart; its tables stay.
     */
    ~DChart()
    {
        ::d_chart_release(this);
    }

    /**
     * @brief Takes what another chart has, giving it this one's.
     *
     * @param[in,out] _other  the other.
     * @return this chart.
     */
    DChart& operator=(
        DChart&& _other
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
        DChart& _other
    ) D_NOEXCEPT
    {
        std::swap(static_cast< ::dj_chart&>(*this),
                  static_cast< ::dj_chart&>(_other));

        return;
    }

    /**
     * @brief Says what it is called.
     *
     * @param[in] _title  its title; "" for none.
     * @param[in] _about  what is said under that; "" for nothing.
     * @return this chart.
     */
    DChart& titled(
        const std::string& _title,
        const std::string& _about = std::string()
    )
    {
        ::d_chart_title(this,
                        _title.c_str(),
                        _about.c_str());

        return *this;
    }

    /**
     * @brief Says how large it is.
     *
     * @param[in] _width   how wide.
     * @param[in] _height  how high.
     * @return this chart.
     */
    DChart& sized(
        double _width,
        double _height
    ) D_NOEXCEPT
    {
        options.width  = _width;
        options.height = _height;

        return *this;
    }

    /**
     * @brief Says what it looks like.
     *
     * @param[in] _look  its colours, its text and what its parts are called.
     * @return this chart.
     */
    DChart& looking(
        const ::dj_look2d& _look
    ) D_NOEXCEPT
    {
        options.look = _look;

        return *this;
    }

    /**
     * @brief Says in what space it is.
     *
     * @param[in] _space  the space: d_chart_round, or a program's own.
     * @return this chart.
     */
    DChart& in(
        const ::dj_chart_space& _space
    ) D_NOEXCEPT
    {
        options.space = _space;

        return *this;
    }

    /**
     * @brief Parts it into panels.
     *
     * @param[in] _columns  the column whose names are side by side; NULL for
     *                      none.
     * @param[in] _rows     the one whose names are over one another; NULL for
     *                      none.
     * @return this chart.
     */
    DChart& panelled(
        const char* _columns,
        const char* _rows    = NULL
    )
    {
        ::d_chart_panels(this,
                         _columns,
                         _rows);

        return *this;
    }

    /**
     * @brief Says what a scale is called.
     *
     * @param[in] _channel  one of its channels.
     * @param[in] _label    what, with its unit; "" for nothing.
     * @return this chart.
     */
    DChart& labelled(
        ::dj_chart_channel _channel,
        const std::string& _label
    )
    {
        ::d_chart_label(this,
                        _channel,
                        _label.c_str());

        return *this;
    }

    /**
     * @brief The scale of a channel, to say what is wanted of it.
     *
     * @param[in] _channel  the channel.
     * @return it.
     */
    D_NODISCARD
    ::dj_chart_scale& scale(
        ::dj_chart_channel _channel
    ) D_NOEXCEPT
    {
        return *::d_chart_scale(this,
                                _channel);
    }

    /**
     * @brief Adds a layer over those there are.
     *
     * @param[in] _frame  its table, which outlives the chart.
     * @param[in] _mark   what each of its rows is drawn as.
     * @return it, for what its rows are drawn by to be said.
     */
    DChartLayer add(
        const ::dj_chart_frame& _frame,
        const ::dj_chart_mark&  _mark
    )
    {
        return DChartLayer(*::d_chart_add(this,
                                          &_frame,
                                          _mark));
    }

    // a table that is gone before the chart is drawn
    DChartLayer add(DChartFrame&&,
                    const ::dj_chart_mark&) = delete;

    /**
     * @brief Draws it in a scene, in the group that is open there.
     *
     * @param[in,out] _scene  the scene.
     * @return true, or false where something it is told can not be, and fault
     *         says what.
     */
    D_NODISCARD
    bool draw(
        ::dj_scene2d& _scene
    )
    {
        return ::d_chart_draw(this,
                              &_scene);
    }

    /**
     * @brief Makes a scene that is the chart and nothing else.
     *
     * @param[in,out] _scene  the scene, which is cleared first.
     * @return true, or false where it could not be drawn, and fault says why.
     */
    D_NODISCARD
    bool picture(
        ::dj_scene2d& _scene
    )
    {
        return ::d_chart_picture(this,
                                 &_scene);
    }

    /**
     * @brief Which row of which layer a thing in the scene is.
     *
     * @param[in] _ref  what the thing is called there.
     * @return it; not found for a thing that is none of the chart's.
     */
    D_NODISCARD
    DChartPicked pick(
        re_std::uint32_t _ref
    ) const D_NOEXCEPT
    {
        DChartPicked picked = { false, 0u, 0u };

        picked.found = ::d_chart_pick(this,
                                      _ref,
                                      &picked.layer,
                                      &picked.row);

        return picked;
    }
};

static_assert(sizeof(DChart) == sizeof( ::dj_chart),
              "a DChart is the C struct and adds nothing to it");

}  // namespace chart
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_CHART_HPP
