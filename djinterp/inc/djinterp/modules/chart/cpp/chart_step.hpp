/*******************************************************************************
* djinterp [chart]                                                chart_step.hpp
*
* What is done to a table before it is drawn: c/chart_step.h's steps, told what
* they go by one after another.
*
* HOW TO USE
* ----------
*     chart::DChartStep sum = chart::DChartStep(
*         d_chart_summary("units", D_CHART_SUM)).with({ "region", "year" });
*
*     chart::DChartFrame sums = chart::chart_steps({ sum }, sales);
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++11 it is empty; what uses it
* links the module's C side.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/chart/cpp/chart_step.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  A STEP
    ------
    1.  The type
         1.  DChartStep
    2.  Running them
         1.  chart_steps
*/

#ifndef DJINTERP_CHART_STEP_HPP
#define DJINTERP_CHART_STEP_HPP 1

// a CPP11 module: below its floor this file is empty, rather than an error
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../../../cpp/djinterp.hpp"  // framework root
#include "../c/chart_step.h"          // dj_chart_step
#include "./chart_frame.hpp"          // DChartFrame
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint32_t
// std
#include <initializer_list>  // std::initializer_list


NS_DJINTERP
namespace chart
{


//==============================================================================
// 1.  A STEP
//==============================================================================

// 1.1    The type
//------------------------------------------------------------------------------
// 1.1.1
// DChartStep
//   struct: a step: the C one. What it is told outlives it; a chart that is
// given one keeps its own.
struct DChartStep : public ::dj_chart_step
{
    /**
     * @brief Takes the C face's.
     *
     * @param[in] _step  it.
     */
    DChartStep(
        const ::dj_chart_step& _step
    ) D_NOEXCEPT
        : ::dj_chart_step(_step)
    {}

    /**
     * @brief A step of a program's own, that is told nothing yet.
     *
     * @param[in] _run  what it does.
     */
    explicit
    DChartStep(
        ::dj_chart_step_fn _run
    ) D_NOEXCEPT
        : ::dj_chart_step(::d_chart_step_of(_run))
    {}

    /**
     * @brief The step whose rows go together by one column more.
     *
     * @param[in] _column  the column.
     * @return it.
     */
    D_NODISCARD
    DChartStep with(
        const char* _column
    ) const D_NOEXCEPT
    {
        return DChartStep(::d_chart_step_by(*this,
                                            _column));
    }

    /**
     * @brief The step whose rows go together by some columns more.
     *
     * @param[in] _columns  the columns.
     * @return it.
     */
    D_NODISCARD
    DChartStep with(
        std::initializer_list<const char*> _columns
    ) const D_NOEXCEPT
    {
        DChartStep step(*this);

        for (const char* column : _columns)
        {
            step = step.with(column);
        }

        return step;
    }

    /**
     * @brief The step that calls what it makes something else.
     *
     * @param[in] _name  what.
     * @return it.
     */
    D_NODISCARD
    DChartStep named(
        const char* _name
    ) const D_NOEXCEPT
    {
        return DChartStep(::d_chart_step_as(*this,
                                            _name));
    }

    /**
     * @brief The step that leaves every row there, with what it found beside
     *        it.
     *
     * @return it.
     */
    D_NODISCARD
    DChartStep keeping() const D_NOEXCEPT
    {
        return DChartStep(::d_chart_step_keeps(*this));
    }
};

static_assert(sizeof(DChartStep) == sizeof( ::dj_chart_step),
              "a DChartStep is the C struct and adds nothing to it");

// 1.2    Running them
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief Does some steps to a table, one after another.
 *
 * @param[in] _steps  the steps.
 * @param[in] _from   the table, which stays as it is.
 * @return what the last of them makes; one that is not whole where one of them
 *         could not be.
 */
D_NODISCARD
inline
DChartFrame
chart_steps(
    std::initializer_list<DChartStep> _steps,
    const ::dj_chart_frame&           _from
)
{
    DChartFrame made;

    (void)::d_chart_steps_run(_steps.begin(),
                              static_cast<re_std::uint32_t>(_steps.size()),
                              &_from,
                              &made);

    return made;
}

}  // namespace chart
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_CHART_STEP_HPP
