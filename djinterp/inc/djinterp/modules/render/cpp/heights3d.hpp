/*******************************************************************************
* djinterp [render]                                                heights3d.hpp
*
* Numbers over a floor, as a landscape: c/heights3d.h's.
*   A DHeights3D is a dj_heights3d with nothing added; its fields are set to
* something else as the C one's are.
*
* HOW TO USE
* ----------
*     DHeights3D land(numbers, 40u);
*
*     land.stand(stage, look.palette);
*     stage.look(land.low, land.high, eye, { 640.0, 440.0 }, paper, ink);
*
* OPTIONS
* -------
*   A DHeights3D's fields.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++11 it is empty; what uses it
* links the module's C side.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/render/cpp/heights3d.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  LANDSCAPES
    ----------
    1.  The type
         1.  DHeights3D
*/

#ifndef DJINTERP_RENDER_HEIGHTS3D_HPP
#define DJINTERP_RENDER_HEIGHTS3D_HPP 1

// a CPP11 module: below its floor this file is empty, rather than an error
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../../../cpp/djinterp.hpp"  // framework root
#include "../c/heights3d.h"           // dj_heights3d
#include "../c/palette2d.h"           // dj_palette2d
#include "./mesh3d.hpp"               // DMesh3D
#include "./stage3d.hpp"              // DStage3D
#include "./vec3d.hpp"                // DVec3D
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint32_t
// std
#include <cstddef>  // std::size_t
#include <vector>   // std::vector


NS_DJINTERP
namespace render3d
{


//==============================================================================
// 1.  LANDSCAPES
//==============================================================================

// 1.1    The type
//------------------------------------------------------------------------------
// 1.1.1
// DHeights3D
//   struct: numbers by where they are, and the box they are in: the C one.
struct DHeights3D : public ::dj_heights3d
{
    /**
     * @brief Finds how far some numbers reach, and gives them a box.
     *
     * @param[in] _numbers  the numbers, row by row, which outlive it; not a
     *                      number where one is missing.
     * @param[in] _columns  how many go along: at least two, as many rows as
     *                      well.
     */
    DHeights3D(
        const std::vector<double>& _numbers,
        re_std::uint32_t           _columns
    ) D_NOEXCEPT
        : ::dj_heights3d(::d_heights3d_of(
              _numbers.data(),
              _columns,
              (_columns > 0u) ? static_cast<re_std::uint32_t>(
                                    _numbers.size() / _columns) : 0u))
    {}

    /**
     * @brief Takes the C face's.
     *
     * @param[in] _of  it.
     */
    DHeights3D(
        const ::dj_heights3d& _of
    ) D_NOEXCEPT
        : ::dj_heights3d(_of)
    {}

    /**
     * @brief Where a height is over a place of the floor.
     *
     * @param[in] _column  how far along.
     * @param[in] _row     which row.
     * @param[in] _height  the height, as the numbers have it.
     * @return it.
     */
    D_NODISCARD
    DVec3D place(
        re_std::uint32_t _column,
        re_std::uint32_t _row,
        double           _height
    ) const D_NOEXCEPT
    {
        return DVec3D(::d_heights3d_place(this,
                                          _column,
                                          _row,
                                          _height));
    }

    /**
     * @brief The landscape as a mesh, a shade at each number: 0 for the least,
     *        1 for the most.
     *
     * @return it; empty without memory.
     */
    D_NODISCARD
    DMesh3D faces() const
    {
        DMesh3D made;

        (void)::d_heights3d_add_faces(this,
                                      &made);

        return made;
    }

    /**
     * @brief Puts the landscape on a stage: its faces, in the colours of how
     *        high they are, and the lines from number to number.
     *
     * @param[in,out] _stage    the stage.
     * @param[in]     _palette  the colours.
     * @param[in]     _lines    whether there are lines.
     * @return `true`, or `false` without memory.
     */
    bool stand(
        DStage3D&             _stage,
        const ::dj_palette2d& _palette,
        bool                  _lines   = true
    ) const
    {
        return ( (_stage.raw() != nullptr) &&
                 (::d_heights3d_stand(this,
                                      &_palette,
                                      _lines,
                                      _stage.raw())) );
    }

    /**
     * @brief Puts its places in an order, the farthest from the eye first;
     *        those where a number is missing are left out.
     *
     * @param[in] _stage  the stage, looked at.
     * @return the places' numbers, a row's number times how many go along and
     *         how far along; none without memory.
     */
    D_NODISCARD
    std::vector<re_std::uint32_t> order(
        const DStage3D& _stage
    ) const
    {
        std::vector<re_std::uint32_t> made(static_cast<std::size_t>(rows) *
                                           columns);
        re_std::uint32_t count = 0u;

        if ( (_stage.raw() == nullptr) ||
             (!::d_heights3d_order(this,
                                   _stage.raw(),
                                   made.data(),
                                   &count)) )
        {
            count = 0u;
        }

        made.resize(count);

        return made;
    }

    /**
     * @brief The lines from number to number, along it and behind.
     *
     * @param[in] _thick  how thick they are.
     * @return them.
     */
    D_NODISCARD
    DMesh3D lines(
        double _thick = 0.007
    ) const
    {
        DMesh3D made;

        (void)::d_heights3d_add_lines(this,
                                      _thick,
                                      &made);

        return made;
    }
};

static_assert(sizeof(DHeights3D) == sizeof( ::dj_heights3d),
              "a DHeights3D is the C struct and adds nothing to it");

}  // namespace render3d
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_RENDER_HEIGHTS3D_HPP
