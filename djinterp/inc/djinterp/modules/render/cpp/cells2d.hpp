/*******************************************************************************
* djinterp [render]                                                  cells2d.hpp
*
* The cells a terminal has, as a value: c/cells2d.h's, and a scene in them
* (c/scene2d_cells.h).
*   A DCells2D is a dj_cells2d that frees itself.
*
* HOW TO USE
* ----------
*     DCells2D cells(scene, DCells2DOptions::of_terminal());
*
*     cells.put_text(2, 0, "Ready", ink, D_CELLS2D_BOLD);
*     std::cout << cells.text();
*
*     DPoint2D under = cells.place(mouse.column, mouse.row);
*
* OPTIONS
* -------
*   DCells2DOptions, in cells2d_options.hpp.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++11 it is empty; what uses it
* links the module's C side.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/render/cpp/cells2d.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CELLS
    -----
    1.  The type
         1.  DCells2D
*/

#ifndef DJINTERP_RENDER_CELLS2D_HPP
#define DJINTERP_RENDER_CELLS2D_HPP 1

// a CPP11 module: below its floor this file is empty, rather than an error
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../../../c/util/color/color_rgb.h"  // dj_color_rgba_u8
#include "../../../cpp/djinterp.hpp"          // framework root
#include "../../../cpp/util/output/output_stream_std.hpp"  // make_sink
#include "../c/cells2d.h"          // dj_cells2d
#include "../c/scene2d_cells.h"    // d_scene2d_draw_cells
#include "./cells2d_options.hpp"   // DCells2DOptions
#include "./point2d.hpp"           // DPoint2D
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint32_t
#include "../../../../re_std/cpp/string_view/string_view_typedefs.hpp"  // re_std::string_view
// std
#include <string>   // std::string
#include <utility>  // std::swap


NS_DJINTERP
namespace render2d
{


//==============================================================================
// 1.  CELLS
//==============================================================================

// 1.1    The type
//------------------------------------------------------------------------------
// 1.1.1
// DCells2D
//   class: a grid of cells: the C one, freed when it goes.
class DCells2D : public ::dj_cells2d
{
public:
    /**
     * @brief Makes cells that hold nothing, and no memory.
     */
    DCells2D() D_NOEXCEPT
    {
        ::d_cells2d_init(this);
    }

    /**
     * @brief Makes empty cells.
     *
     * @param[in] _columns  how many across.
     * @param[in] _rows     how many down. Without memory there are none.
     * @param[in] _paper    the colour behind them.
     */
    DCells2D(
        re_std::uint32_t          _columns,
        re_std::uint32_t          _rows,
        const ::dj_color_rgba_u8& _paper
    )
    {
        ::d_cells2d_init(this);
        (void)::d_cells2d_open(this,
                               _columns,
                               _rows,
                               _paper);
    }

    /**
     * @brief Makes the cells a scene is drawn in.
     *
     * @param[in] _scene    the scene, finished.
     * @param[in] _options  how.
     */
    explicit
    DCells2D(
        const ::dj_scene2d&    _scene,
        const DCells2DOptions& _options = DCells2DOptions()
    )
    {
        ::d_cells2d_init(this);
        (void)draw(_scene,
                   _options);
    }

    DCells2D(const DCells2D&)            = delete;
    DCells2D& operator=(const DCells2D&) = delete;

    /**
     * @brief Takes the memory of another grid of cells, leaving it empty.
     *
     * @param[in,out] _other  the other.
     */
    DCells2D(
        DCells2D&& _other
    ) D_NOEXCEPT
    {
        ::d_cells2d_init(this);
        swap(_other);
    }

    /**
     * @brief Frees the grid of cells.
     */
    ~DCells2D()
    {
        ::d_cells2d_release(this);
    }

    /**
     * @brief Takes the memory of another grid of cells, giving it this one's.
     *
     * @param[in,out] _other  the other.
     * @return this grid of cells.
     */
    DCells2D& operator=(
        DCells2D&& _other
    ) D_NOEXCEPT
    {
        swap(_other);

        return *this;
    }

    /**
     * @brief Exchanges two grids of cells.
     *
     * @param[in,out] _other  the other.
     */
    void swap(
        DCells2D& _other
    ) D_NOEXCEPT
    {
        std::swap(static_cast< ::dj_cells2d&>(*this),
                  static_cast< ::dj_cells2d&>(_other));

        return;
    }

    /**
     * @brief Sees that there are as many cells as are wanted, each empty.
     *
     * @param[in] _columns  how many across.
     * @param[in] _rows     how many down.
     * @param[in] _paper    the colour behind them.
     * @return `true`, or `false` without memory.
     */
    bool open(
        re_std::uint32_t          _columns,
        re_std::uint32_t          _rows,
        const ::dj_color_rgba_u8& _paper
    )
    {
        return ::d_cells2d_open(this,
                                _columns,
                                _rows,
                                _paper);
    }

    /**
     * @brief Draws a scene, in the memory there is where that is enough.
     *
     * @param[in] _scene    the scene.
     * @param[in] _options  how.
     * @return `true`, or `false` without memory, or for a scene that is not
     *         finished.
     */
    bool draw(
        const ::dj_scene2d&    _scene,
        const DCells2DOptions& _options = DCells2DOptions()
    )
    {
        return ::d_scene2d_draw_cells(this,
                                      &_scene,
                                      &_options);
    }

    /**
     * @brief A cell.
     *
     * @param[in] _column  which column; there is one such.
     * @param[in] _row     which row.
     * @return it, to be read or changed.
     */
    D_NODISCARD
    ::dj_cells2d_cell& at(
        re_std::uint32_t _column,
        re_std::uint32_t _row
    ) const D_NOEXCEPT
    {
        return *::d_cells2d_at(this,
                               _column,
                               _row);
    }

    /**
     * @brief The character of a cell where there are no colours.
     *
     * @param[in] _column  which column; there is one such.
     * @param[in] _row     which row.
     * @param[in] _ascii   whether only what ASCII has will do.
     * @return its own, or a pattern for what is filled; a blank for nothing.
     */
    D_NODISCARD
    re_std::uint32_t plain(
        re_std::uint32_t _column,
        re_std::uint32_t _row,
        bool             _ascii  = false
    ) const D_NOEXCEPT
    {
        return ::d_cells2d_plain(this,
                                 &at(_column,
                                     _row),
                                 _ascii);
    }

    /**
     * @brief Writes a line of text in a row, on the paper that is there.
     *
     * @param[in] _column  where it begins.
     * @param[in] _row     which row.
     * @param[in] _text    the text, UTF-8.
     * @param[in] _ink     its colour.
     * @param[in] _flags   D_CELLS2D_BOLD, or 0.
     * @return the column after it.
     */
    long put_text(
        long                      _column,
        long                      _row,
        re_std::string_view       _text,
        const ::dj_color_rgba_u8& _ink,
        re_std::uint32_t          _flags  = 0u
    )
    {
        return ::d_cells2d_put_text(this,
                                    _column,
                                    _row,
                                    _text.data(),
                                    _text.size(),
                                    _ink,
                                    _flags);
    }

    /**
     * @brief Draws a line about a box of the scene, over what is there.
     *
     * @param[in] _box    the box, in the scene's units.
     * @param[in] _color  the colour.
     */
    void outline(
        const ::dj_rect2d&        _box,
        const ::dj_color_rgba_u8& _color
    )
    {
        ::d_cells2d_outline(this,
                            _box,
                            _color,
                            how.ascii);

        return;
    }

    /**
     * @brief The place of the scene that is in the middle of a cell, for a
     *        mouse.
     *
     * @param[in] _column  which column.
     * @param[in] _row     which row.
     * @return the place.
     */
    D_NODISCARD
    DPoint2D place(
        re_std::uint32_t _column,
        re_std::uint32_t _row
    ) const D_NOEXCEPT
    {
        return DPoint2D(::d_camera2d_from_window(&camera,
                                                 _column + 0.5,
                                                 _row + 0.5));
    }

    /**
     * @brief The cells with a terminal's codes, as they were drawn.
     *
     * @return the text, a line for each row.
     */
    D_NODISCARD
    std::string text() const
    {
        return written(nullptr);
    }

    /**
     * @brief The cells with a terminal's codes, for another terminal than the
     *        one they were drawn for.
     *
     * @param[in] _options  how that one is.
     * @return the text, a line for each row.
     */
    D_NODISCARD
    std::string text(
        const DCells2DOptions& _options
    ) const
    {
        return written(&_options);
    }

private:
    /**
     * @brief The cells with a terminal's codes.
     *
     * @param[in] _options  how; `nullptr` for how they were drawn.
     * @return the text.
     */
    std::string written(
        const ::dj_cells2d_options* _options
    ) const
    {
        std::string out;

        (void)::d_cells2d_write(this,
                                _options,
                                make_sink(out));

        return out;
    }
};

static_assert(sizeof(DCells2D) == sizeof( ::dj_cells2d),
              "a DCells2D is the C struct and adds nothing to it");

}  // namespace render2d
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_RENDER_CELLS2D_HPP
