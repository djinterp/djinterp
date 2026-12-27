/*******************************************************************************
* djinterp [render]                                                 matrix2d.hpp
*
* What is tied to what, as a table with a cell for each tie: c/matrix2d.h's.
*
* HOW TO USE
* ----------
*     std::vector< ::dj_matrix2d_thing> things;
*     std::vector< ::dj_matrix2d_tie>   ties;
*     DMatrix2D                         table;
*
*     things.push_back(DMatrix2DThing("read"));
*     ties.push_back({ 0u, 1u, 2.5 });
*     ...
*     if (table.lay(things, ties, look))
*     {
*         table.draw(scene, look);
*     }
*
* OPTIONS
* -------
*   DMatrix2DOptions, in matrix2d_options.hpp.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++11 it is empty; what uses it
* links the module's C side.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/render/cpp/matrix2d.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  A TABLE OF TIES
    ---------------
    1.  The types
         1.  DMatrix2DThing
         2.  DMatrix2D
*/

#ifndef DJINTERP_RENDER_MATRIX2D_HPP
#define DJINTERP_RENDER_MATRIX2D_HPP 1

// a CPP11 module: below its floor this file is empty, rather than an error
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../../../cpp/djinterp.hpp"  // framework root
#include "../c/look2d.h"              // dj_look2d
#include "../c/matrix2d.h"            // dj_matrix2d
#include "./matrix2d_options.hpp"     // DMatrix2DOptions
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint32_t
// std
#include <utility>  // std::swap
#include <vector>  // std::vector


NS_DJINTERP
namespace render2d
{


//==============================================================================
// 1.  A TABLE OF TIES
//==============================================================================

// 1.1    The types
//------------------------------------------------------------------------------
// 1.1.1
// DMatrix2DThing
//   struct: a thing, a row and a column: the C one.
struct DMatrix2DThing : public ::dj_matrix2d_thing
{
    /**
     * @brief Makes a thing.
     *
     * @param[in] _label  what it is called, which outlives the table.
     * @param[in] _group  which group it is of.
     * @param[in] _paint  the group's colour.
     */
    explicit
    DMatrix2DThing(
        const char*               _label,
        re_std::uint32_t          _group = 0u,
        const ::dj_scene2d_paint& _paint = ::d_scene2d_paint_none()
    ) D_NOEXCEPT
        : ::dj_matrix2d_thing(::d_matrix2d_thing_of(_label,
                                                     _group,
                                                     _paint))
    {}

    /**
     * @brief Says what its name is called in a scene.
     *
     * @param[in] _ref  it.
     * @return this thing.
     */
    DMatrix2DThing& name(
        re_std::uint32_t _ref
    ) D_NOEXCEPT
    {
        ref = _ref;

        return *this;
    }
};

// 1.1.2
// DMatrix2D
//   class: a table of ties: the C one, which frees its cells.
class DMatrix2D : public ::dj_matrix2d
{
public:
    /**
     * @brief Begins with nothing in the table.
     */
    DMatrix2D() D_NOEXCEPT
        : ::dj_matrix2d()
    {}

    DMatrix2D(const DMatrix2D&)            = delete;
    DMatrix2D& operator=(const DMatrix2D&) = delete;

    /**
     * @brief Takes the memory of another table, leaving it empty.
     *
     * @param[in,out] _other  the other.
     */
    DMatrix2D(
        DMatrix2D&& _other
    ) D_NOEXCEPT
    {
        static_cast< ::dj_matrix2d&>(*this) = ::dj_matrix2d();
        swap(_other);
    }

    /**
     * @brief Frees the table.
     */
    ~DMatrix2D()
    {
        ::d_matrix2d_release(this);
    }

    /**
     * @brief Takes the memory of another table, giving it this one's.
     *
     * @param[in,out] _other  the other.
     * @return this table.
     */
    DMatrix2D& operator=(
        DMatrix2D&& _other
    ) D_NOEXCEPT
    {
        swap(_other);

        return *this;
    }

    /**
     * @brief Exchanges two tables.
     *
     * @param[in,out] _other  the other.
     */
    void swap(
        DMatrix2D& _other
    ) D_NOEXCEPT
    {
        std::swap(static_cast< ::dj_matrix2d&>(*this),
                  static_cast< ::dj_matrix2d&>(_other));

        return;
    }

    /**
     * @brief Lays a table of ties out.
     *
     * @param[in] _things   the things in the order they stand in, which outlive
     *                      it.
     * @param[in] _ties     what goes between them.
     * @param[in] _look     what it looks like, for how large its names are.
     * @param[in] _options  how it is drawn.
     * @return `true`, or `false` without memory.
     */
    D_NODISCARD
    bool lay(
        const std::vector< ::dj_matrix2d_thing>& _things,
        const std::vector< ::dj_matrix2d_tie>&   _ties,
        const ::dj_look2d&                       _look,
        const ::dj_matrix2d_options&             _options = DMatrix2DOptions()
    ) D_NOEXCEPT
    {
        const re_std::uint32_t things_there =
            static_cast<re_std::uint32_t>(_things.size());
        const re_std::uint32_t ties_there   =
            static_cast<re_std::uint32_t>(_ties.size());

        ::d_matrix2d_release(this);

        return ::d_matrix2d_lay(this,
                                _things.data(),
                                things_there,
                                _ties.data(),
                                ties_there,
                                &_look,
                                &_options);
    }

    /**
     * @brief How much goes from one thing to another.
     *
     * @param[in] _row     the row.
     * @param[in] _column  the column.
     * @return it; below 0 for no tie.
     */
    D_NODISCARD
    double weight(
        re_std::uint32_t _row,
        re_std::uint32_t _column
    ) const D_NOEXCEPT
    {
        return ::d_matrix2d_weight(this,
                                   _row,
                                   _column);
    }

    /**
     * @brief Where the middle of a row is, down, and that of its column,
     *        across.
     *
     * @param[in] _at  which.
     * @return it.
     */
    D_NODISCARD
    double middle(
        re_std::uint32_t _at
    ) const D_NOEXCEPT
    {
        return ::d_matrix2d_middle(this,
                                   _at);
    }

    /**
     * @brief Draws a table of ties.
     *
     * @param[in,out] _scene  the scene.
     * @param[in]     _look   what it looks like.
     * @return this table.
     */
    const DMatrix2D& draw(
        ::dj_scene2d&      _scene,
        const ::dj_look2d& _look
    ) const
    {
        ::d_matrix2d_draw(this,
                          &_look,
                          &_scene);

        return *this;
    }
};

static_assert(sizeof(DMatrix2DThing) == sizeof( ::dj_matrix2d_thing),
              "a DMatrix2DThing is the C struct and adds nothing to it");
static_assert(sizeof(DMatrix2D) == sizeof( ::dj_matrix2d),
              "a DMatrix2D is the C struct and adds nothing to it");

}  // namespace render2d
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_RENDER_MATRIX2D_HPP
