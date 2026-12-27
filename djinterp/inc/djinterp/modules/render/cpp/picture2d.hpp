/*******************************************************************************
* djinterp [render]                                                picture2d.hpp
*
* Pictures drawn at the size they are asked for, as values: c/picture2d.h's.
*   A DPicture2D is a dj_picture2d that frees and copies itself. It is made of a
* surface, of anything that draws on one, or by what makes pictures of its own,
* as a stage does (stage3d.hpp).
*
* HOW TO USE
* ----------
*     DPicture2D photo(pixels);
*
*     DPicture2D field = picture2d_of([](dj_surface2d& _out)
*     {
*         ...              // _out.width by _out.height pixels
*         return true;
*     });
*
*     field.draw(surface);
*     scene.picture({ 0.0, 0.0 }, { 320.0, 200.0 }, std::move(field));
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
* path:      /inc/djinterp/modules/render/cpp/picture2d.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  PICTURES
    --------
    1.  The type
         1.  DPicture2D
    2.  Of what draws one
         1.  picture2d_of
*/

#ifndef DJINTERP_RENDER_PICTURE2D_HPP
#define DJINTERP_RENDER_PICTURE2D_HPP 1

// a CPP11 module: below its floor this file is empty, rather than an error
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../../../cpp/djinterp.hpp"  // framework root
#include "../c/picture2d.h"           // dj_picture2d
#include "../c/surface2d.h"           // dj_surface2d
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint32_t
// std
#include <new>      // std::nothrow
#include <utility>  // std::move, std::swap


NS_DJINTERP
namespace render2d
{


//==============================================================================
// 1.  PICTURES
//==============================================================================

// 1.1    The type
//------------------------------------------------------------------------------
// 1.1.1
// DPicture2D
//   class: a picture that owns what it is drawn of: the C one, freed when it
// goes.
class DPicture2D : public ::dj_picture2d
{
public:
    /**
     * @brief Makes a picture of nothing.
     */
    DPicture2D() D_NOEXCEPT
    {
        clear();
    }

    /**
     * @brief Makes a picture of pixels, which are copied.
     *
     * @param[in] _pixels  the pixels. Without memory the picture is empty.
     * @param[in] _smooth  whether they are smoothed where they are drawn at
     *                     another size.
     */
    explicit
    DPicture2D(
        const ::dj_surface2d& _pixels,
        bool                  _smooth = true
    )
    {
        if (!::d_picture2d_of_surface(&_pixels,
                                      _smooth,
                                      this))
        {
            clear();
        }
    }

    /**
     * @brief Copies a picture.
     *
     * @param[in] _other  the other. Without memory the copy is empty.
     */
    DPicture2D(
        const DPicture2D& _other
    )
    {
        if (!::d_picture2d_copy(this,
                                &_other))
        {
            clear();
        }
    }

    /**
     * @brief Takes the memory of another picture, leaving it empty.
     *
     * @param[in,out] _other  the other.
     */
    DPicture2D(
        DPicture2D&& _other
    ) D_NOEXCEPT
    {
        clear();
        swap(_other);
    }

    /**
     * @brief Frees the picture.
     */
    ~DPicture2D()
    {
        ::d_picture2d_release(this);
    }

    /**
     * @brief Takes another picture: a copy of it, or, where it is given up, the
     *        picture itself.
     *
     * @param[in] _other  the other.
     * @return this picture.
     */
    DPicture2D& operator=(
        DPicture2D _other
    ) D_NOEXCEPT
    {
        swap(_other);

        return *this;
    }

    /**
     * @brief Exchanges two pictures.
     *
     * @param[in,out] _other  the other.
     */
    void swap(
        DPicture2D& _other
    ) D_NOEXCEPT
    {
        std::swap(static_cast< ::dj_picture2d&>(*this),
                  static_cast< ::dj_picture2d&>(_other));

        return;
    }

    /**
     * @brief Whether there is nothing to draw.
     *
     * @return `true` if so.
     */
    D_NODISCARD
    bool empty() const D_NOEXCEPT
    {
        return (state == nullptr);
    }

    /**
     * @brief Draws the picture over the whole of a surface.
     *
     * @param[in,out] _out  the surface.
     * @return `true`, or `false` where it cannot be, or there is none.
     */
    bool draw(
        ::dj_surface2d& _out
    ) const
    {
        return ::d_picture2d_draw(this,
                                  &_out);
    }

private:
    /**
     * @brief Leaves nothing, and frees nothing.
     */
    void clear() D_NOEXCEPT
    {
        ops    = nullptr;
        state  = nullptr;
        width  = 0u;
        height = 0u;
        serial = 0u;

        return;
    }
};

static_assert(sizeof(DPicture2D) == sizeof( ::dj_picture2d),
              "a DPicture2D is the C struct and adds nothing to it");

// 1.2    Of what draws one
//------------------------------------------------------------------------------
NS_INTERNAL

    // picture2d_ops
    //   struct: what C calls for a picture that a function draws. Nothing is
    // thrown out of it.
    template<typename _Draw>
    struct picture2d_ops
    {
        /**
         * @brief Draws.
         *
         * @param[in]     _state  the function.
         * @param[in,out] _out    the surface.
         * @return what the function gave; `false` where it threw.
         */
        static bool draw(
            const void*     _state,
            ::dj_surface2d* _out
        )
        {
            D_TRY
            {
                return (*static_cast<const _Draw*>(_state))(*_out);
            }
            D_CATCH_ALL
            {
                return false;
            }
        }

        /**
         * @brief Copies the function.
         *
         * @param[in] _state  the function.
         * @return the copy; `nullptr` without memory, or where it threw.
         */
        static void* copy(
            const void* _state
        )
        {
            D_TRY
            {
                const _Draw& from = *static_cast<const _Draw*>(_state);

                return new (std::nothrow) _Draw(from);
            }
            D_CATCH_ALL
            {
                return nullptr;
            }
        }

        /**
         * @brief Frees the function.
         *
         * @param[in] _state  the function.
         */
        static void release(
            void* _state
        )
        {
            delete static_cast<_Draw*>(_state);

            return;
        }
    };

NS_END  // internal

// 1.2.1
/**
 * @brief A picture that a function draws, on a surface of any size: a field, a
 *        view of something, anything that is pixels in the end.
 *
 * @tparam _Draw  what draws: called as bool(dj_surface2d&), any number of times
 *                and on any thread, and copied with the picture.
 * @param[in] _draw    the function.
 * @param[in] _width   the width in pixels it is best drawn at; 0 where any is
 *                     as good.
 * @param[in] _height  the height, likewise.
 * @return the picture; an empty one without memory.
 */
template<typename _Draw>
inline
DPicture2D
picture2d_of(
    _Draw            _draw,
    re_std::uint32_t _width  = 0u,
    re_std::uint32_t _height = 0u
)
{
    static const ::dj_picture2d_ops ops =
    {
        &internal::picture2d_ops<_Draw>::draw,
        &internal::picture2d_ops<_Draw>::copy,
        &internal::picture2d_ops<_Draw>::release
    };
    DPicture2D made;

    made.state = new (std::nothrow) _Draw(std::move(_draw));

    if (made.state != nullptr)
    {
        made.ops    = &ops;
        made.width  = _width;
        made.height = _height;
    }

    return made;
}

}  // namespace render2d
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_RENDER_PICTURE2D_HPP
