/*******************************************************************************
* djinterp [render]                                                 labels2d.hpp
*
* Room for words in a picture, as a value: c/labels2d.h's.
*   A DLabels2D is a dj_labels2d that frees itself.
*
* HOW TO USE
* ----------
*     DLabels2D labels(plot);
*
*     labels.take(dot);
*
*     if (labels.try_take(above))
*     {
*         ...  // written there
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
* path:      /inc/djinterp/modules/render/cpp/labels2d.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  LABELS
    ------
    1.  The type
         1.  DLabels2D
*/

#ifndef DJINTERP_RENDER_LABELS2D_HPP
#define DJINTERP_RENDER_LABELS2D_HPP 1

// a CPP11 module: below its floor this file is empty, rather than an error
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../../../cpp/djinterp.hpp"  // framework root
#include "../c/affine2d.h"            // dj_rect2d
#include "../c/labels2d.h"            // dj_labels2d
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint32_t
// std
#include <cstddef>  // NULL
#include <utility>  // std::swap


NS_DJINTERP
namespace render2d
{


//==============================================================================
// 1.  LABELS
//==============================================================================

// 1.1    The type
//------------------------------------------------------------------------------
// 1.1.1
// DLabels2D
//   class: the boxes that are taken: the C one's, freed when it goes.
class DLabels2D : public ::dj_labels2d
{
public:
    /**
     * @brief Begins with nothing taken.
     *
     * @param[in] _within  the box labels are kept in; one that holds nothing
     *                     for anywhere.
     */
    explicit
    DLabels2D(
        const ::dj_rect2d& _within = ::d_rect2d_none()
    ) D_NOEXCEPT
    {
        ::d_labels2d_init(this,
                          _within);
    }

    DLabels2D(const DLabels2D&)            = delete;
    DLabels2D& operator=(const DLabels2D&) = delete;

    /**
     * @brief Takes the memory of another set of labels, leaving it empty.
     *
     * @param[in,out] _other  the other.
     */
    DLabels2D(
        DLabels2D&& _other
    ) D_NOEXCEPT
    {
        ::d_labels2d_init(this,
                          ::d_rect2d_none());
        swap(_other);
    }

    /**
     * @brief Frees the set of labels.
     */
    ~DLabels2D()
    {
        ::d_labels2d_release(this);
    }

    /**
     * @brief Takes the memory of another set of labels, giving it this one's.
     *
     * @param[in,out] _other  the other.
     * @return this set of labels.
     */
    DLabels2D& operator=(
        DLabels2D&& _other
    ) D_NOEXCEPT
    {
        swap(_other);

        return *this;
    }

    /**
     * @brief Exchanges two sets of labels.
     *
     * @param[in,out] _other  the other.
     */
    void swap(
        DLabels2D& _other
    ) D_NOEXCEPT
    {
        std::swap(static_cast< ::dj_labels2d&>(*this),
                  static_cast< ::dj_labels2d&>(_other));

        return;
    }

    /**
     * @brief Leaves nothing taken, and keeps the memory.
     */
    void clear() D_NOEXCEPT
    {
        ::d_labels2d_clear(this);

        return;
    }

    /**
     * @brief Whether a box is free.
     *
     * @param[in] _box    the box.
     * @param[in] _apart  how much is to be between it and what is taken.
     * @return `true` if so.
     */
    D_NODISCARD
    bool is_free(
        const ::dj_rect2d& _box,
        double             _apart = 0.0
    ) const D_NOEXCEPT
    {
        return ::d_labels2d_is_free(this,
                                    _box,
                                    _apart);
    }

    /**
     * @brief Says that something is where a box is.
     *
     * @param[in] _box  the box.
     * @return `true`, or `false` without memory.
     */
    bool take(
        const ::dj_rect2d& _box
    ) D_NOEXCEPT
    {
        return ::d_labels2d_take(this,
                                 _box);
    }

    /**
     * @brief Finds room for words beside a box: to its right, to its left, over
     *        it or under; and where no line runs, if there is such a place.
     *
     * @param[in]  _of          what the words are of.
     * @param[in]  _size        how wide and how high they are.
     * @param[in]  _gap         how far from it they are.
     * @param[out] _out         receives the box of the words.
     * @param[in]  _lines       the ends of the lines, two for each.
     * @param[in]  _line_count  how many lines.
     * @return `true` if there was some, which is now taken.
     */
    bool beside(
        const ::dj_rect2d&  _of,
        const ::dj_point2d& _size,
        double              _gap,
        ::dj_rect2d&        _out,
        const ::dj_point2d* _lines      = NULL,
        re_std::uint32_t    _line_count = 0u
    ) D_NOEXCEPT
    {
        return ::d_labels2d_beside(this,
                                   _of,
                                   _size,
                                   _gap,
                                   _lines,
                                   _line_count,
                                   &_out);
    }

    /**
     * @brief Takes a box, if it is free.
     *
     * @param[in] _box    the box.
     * @param[in] _apart  how much is to be between it and what is taken.
     * @return `true` if it was, and is now taken.
     */
    bool try_take(
        const ::dj_rect2d& _box,
        double             _apart = 0.0
    ) D_NOEXCEPT
    {
        return ::d_labels2d_try(this,
                                _box,
                                _apart);
    }
};

static_assert(sizeof(DLabels2D) == sizeof( ::dj_labels2d),
              "a DLabels2D is the C struct and adds nothing to it");

}  // namespace render2d
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_RENDER_LABELS2D_HPP
