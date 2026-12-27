/*******************************************************************************
* djinterp [render]                                                  scale2d.hpp
*
* Scales, as values: c/scale2d.h's.
*   A DScale2D is a dj_scale2d with nothing added.
*
* HOW TO USE
* ----------
*     DScale2D up = DScale2D::linear(0.0, 137.0, 5u, true).range(320.0, 20.0);
*
*     for (std::uint32_t at = 0u; at < up.tick_count(); ++at)
*     {
*         draw(up.tick(at), up(up.tick(at)));
*     }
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
* path:      /inc/djinterp/modules/render/cpp/scale2d.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SCALES
    ------
    1.  The type
         1.  DScale2D
*/

#ifndef DJINTERP_RENDER_SCALE2D_HPP
#define DJINTERP_RENDER_SCALE2D_HPP 1

// a CPP11 module: below its floor this file is empty, rather than an error
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../../../cpp/djinterp.hpp"  // framework root
#include "../c/scale2d.h"             // dj_scale2d
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint32_t


NS_DJINTERP
namespace render2d
{


//==============================================================================
// 1.  SCALES
//==============================================================================

// 1.1    The type
//------------------------------------------------------------------------------
// 1.1.1
// DScale2D
//   struct: a scale: the C one.
struct DScale2D : public ::dj_scale2d
{
    /**
     * @brief Takes the C face's scale.
     *
     * @param[in] _of  the scale.
     */
    DScale2D(
        const ::dj_scale2d& _of
    ) D_NOEXCEPT
        : ::dj_scale2d(_of)
    {}

    /**
     * @brief A linear scale over some numbers, begun and ended where a person
     *        would.
     *
     * @param[in] _least  the least of them.
     * @param[in] _most   the most.
     * @param[in] _ticks  about how many ticks it has room for.
     * @param[in] _zero   whether it has 0 in it whatever they are.
     * @return it, its places from 0 to 1.
     */
    D_NODISCARD
    static DScale2D linear(
        double           _least,
        double           _most,
        re_std::uint32_t _ticks = 5u,
        bool             _zero  = false
    ) D_NOEXCEPT
    {
        return DScale2D(::d_scale2d_linear(_least,
                                           _most,
                                           _ticks,
                                           _zero));
    }

    /**
     * @brief A logarithmic scale over some numbers, from a power of ten to one.
     *
     * @param[in] _least  the least of them, above 0.
     * @param[in] _most   the most.
     * @return it, its places from 0 to 1.
     */
    D_NODISCARD
    static DScale2D log(
        double _least,
        double _most
    ) D_NOEXCEPT
    {
        return DScale2D(::d_scale2d_log(_least,
                                        _most));
    }

    /**
     * @brief A scale with a room for each of some things.
     *
     * @param[in] _count  how many.
     * @return it, its places from 0 to 1.
     */
    D_NODISCARD
    static DScale2D band(
        re_std::uint32_t _count
    ) D_NOEXCEPT
    {
        return DScale2D(::d_scale2d_band(_count));
    }

    /**
     * @brief Says where the scale is in a picture.
     *
     * @param[in] _start  where it begins.
     * @param[in] _end    where it ends; less than that for one that goes up a
     *                    picture.
     * @return this scale.
     */
    DScale2D& range(
        double _start,
        double _end
    ) D_NOEXCEPT
    {
        start = _start;
        end   = _end;

        return *this;
    }

    /**
     * @brief Holds a linear scale to a range of its own, its ticks where they
     *        were.
     *
     * @param[in] _from  where it begins.
     * @param[in] _to    where it ends.
     * @return this scale.
     */
    DScale2D& hold(
        double _from,
        double _to
    ) D_NOEXCEPT
    {
        ::d_scale2d_hold(this,
                         _from,
                         _to);

        return *this;
    }

    /**
     * @brief Keeps a linear scale to whole numbers.
     *
     * @return this scale.
     */
    DScale2D& whole() D_NOEXCEPT
    {
        ::d_scale2d_whole(this);

        return *this;
    }

    /**
     * @brief Where a value is.
     *
     * @param[in] _value  the value; a number of a band's things, from 0.
     * @return the place.
     */
    D_NODISCARD
    double operator()(
        double _value
    ) const D_NOEXCEPT
    {
        return ::d_scale2d_place(this,
                                 _value);
    }

    /**
     * @brief What value a place is.
     *
     * @param[in] _place  the place.
     * @return the value.
     */
    D_NODISCARD
    double value(
        double _place
    ) const D_NOEXCEPT
    {
        return ::d_scale2d_value(this,
                                 _place);
    }

    /**
     * @brief How wide the room of a thing of a band is.
     *
     * @return it.
     */
    D_NODISCARD
    double room() const D_NOEXCEPT
    {
        return ::d_scale2d_room(this);
    }

    /**
     * @brief How many ticks the scale has.
     *
     * @return how many.
     */
    D_NODISCARD
    re_std::uint32_t tick_count() const D_NOEXCEPT
    {
        return ::d_scale2d_tick_count(this);
    }

    /**
     * @brief The value of a tick.
     *
     * @param[in] _at  which, from 0.
     * @return the value.
     */
    D_NODISCARD
    double tick(
        re_std::uint32_t _at
    ) const D_NOEXCEPT
    {
        return ::d_scale2d_tick(this,
                                _at);
    }
};

static_assert(sizeof(DScale2D) == sizeof( ::dj_scale2d),
              "a DScale2D is the C struct and adds nothing to it");

}  // namespace render2d
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_RENDER_SCALE2D_HPP
