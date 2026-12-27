/*******************************************************************************
* djinterp [render]                                                   bins2d.hpp
*
* How often each size comes: numbers counted in the steps of a scale, as a
* value: c/bins2d.h's.
*
* HOW TO USE
* ----------
*     const DBins2D       bins(ages);
*     std::vector<double> counts = bins.fill(ages);
*
*     options.bins = &bins;
*     chart.place_count = bins.count();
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
* path:      /inc/djinterp/modules/render/cpp/bins2d.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  BINS
    ----
    1.  The type
         1.  DBins2D
*/

#ifndef DJINTERP_RENDER_BINS2D_HPP
#define DJINTERP_RENDER_BINS2D_HPP 1

// a CPP11 module: below its floor this file is empty, rather than an error
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../../../cpp/djinterp.hpp"  // framework root
#include "../c/bins2d.h"              // d_bins2d_of
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint32_t
// std
#include <cmath>  // HUGE_VAL, std::floor, std::isnan
#include <cstddef>  // std::size_t
#include <string>  // std::string
#include <vector>  // std::vector


NS_DJINTERP
namespace render2d
{


//==============================================================================
// 1.  BINS
//==============================================================================

// 1.1    The type
//------------------------------------------------------------------------------
// 1.1.1
// DBins2D
//   struct: bins: a scale, a step a bin.
struct DBins2D : public ::dj_scale2d
{
    /**
     * @brief Makes bins for some numbers.
     *
     * @param[in] _numbers  the numbers; one that is missing is not a number.
     * @param[in] _wanted   about how many bins; below 1 for as many as are
     *                      right.
     */
    explicit
    DBins2D(
        const std::vector<double>& _numbers,
        double                     _wanted  = 0.0
    )
        : ::dj_scale2d(of(_numbers,
                          _wanted))
    {}

    /**
     * @brief How many bins there are.
     *
     * @return it.
     */
    D_NODISCARD
    re_std::uint32_t count() const D_NOEXCEPT
    {
        return ::d_bins2d_count(this);
    }

    /**
     * @brief Where the middle of a bin is.
     *
     * @param[in] _at  which bin, from 0.
     * @return the number.
     */
    D_NODISCARD
    double middle(
        re_std::uint32_t _at
    ) const D_NOEXCEPT
    {
        return ::d_bins2d_middle(this,
                                 _at);
    }

    /**
     * @brief Which bin a number is in.
     *
     * @param[in] _value  the number.
     * @return the bin; how many there are for a number in none.
     */
    D_NODISCARD
    re_std::uint32_t find(
        double _value
    ) const D_NOEXCEPT
    {
        return ::d_bins2d_find(this,
                               _value);
    }

    /**
     * @brief Counts numbers.
     *
     * @param[in] _numbers  the numbers.
     * @return how many there are in each bin.
     */
    D_NODISCARD
    std::vector<double> fill(
        const std::vector<double>& _numbers
    ) const
    {
        std::vector<double> counts(count());

        if (!counts.empty())
        {
            (void)::d_bins2d_fill(this,
                                  _numbers.data(),
                                  _numbers.size(),
                                  counts.data());
        }

        return counts;
    }

    /**
     * @brief Writes from where to where a bin goes.
     *
     * @param[in] _format  how the numbers are written.
     * @param[in] _at      which bin, from 0.
     * @return the text.
     */
    D_NODISCARD
    std::string write(
        const ::dj_number_text& _format,
        re_std::uint32_t        _at
    ) const
    {
        char              text[D_BINS2D_TEXT_MAX];  // filled before it is read
        const std::size_t size = ::d_bins2d_write(this,
                                                  &_format,
                                                  _at,
                                                  text);

        return std::string(text,
                           size);
    }

private:
    /**
     * @brief Makes bins for some numbers.
     *
     * @param[in] _numbers  the numbers.
     * @param[in] _wanted   about how many bins.
     * @return a scale, a step a bin.
     */
    static ::dj_scale2d of(
        const std::vector<double>& _numbers,
        double                     _wanted
    )
    {
        double least = HUGE_VAL;
        double most  = -HUGE_VAL;
        bool   whole = true;

        for (const double each : _numbers)
        {
            if (!std::isnan(each))
            {
                least = (each < least) ? each : least;
                most  = (each > most) ? each : most;
                whole = ( (whole) &&
                          (each == std::floor(each)) );
            }
        }

        return ::d_bins2d_of(least,
                             most,
                             _numbers.size(),
                             _wanted,
                             whole);
    }
};

static_assert(sizeof(DBins2D) == sizeof( ::dj_scale2d),
              "a DBins2D is the C struct and adds nothing to it");

}  // namespace render2d
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_RENDER_BINS2D_HPP
