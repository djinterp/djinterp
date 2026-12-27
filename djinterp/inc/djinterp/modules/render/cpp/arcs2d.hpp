/*******************************************************************************
* djinterp [render]                                                   arcs2d.hpp
*
* Things in a row, and the lines between them as arcs over it: c/arcs2d.h's.
*   Its things and its lines are a diagram's (diagram2d.hpp).
*
* HOW TO USE
* ----------
*     std::vector< ::dj_diagram2d_node> nodes;
*     std::vector< ::dj_diagram2d_link> links;
*     DArcs2D                           row;
*
*     nodes.push_back(DDiagram2DNode("read"));
*     ...
*     if (row.lay(nodes, links, look))
*     {
*         row.draw(scene, look);
*     }
*
* OPTIONS
* -------
*   DArcs2DOptions, in arcs2d_options.hpp.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++11 it is empty; what uses it
* links the module's C side.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/render/cpp/arcs2d.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  A ROW
    -----
    1.  The type
         1.  DArcs2D
*/

#ifndef DJINTERP_RENDER_ARCS2D_HPP
#define DJINTERP_RENDER_ARCS2D_HPP 1

// a CPP11 module: below its floor this file is empty, rather than an error
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../../../cpp/djinterp.hpp"  // framework root
#include "../c/arcs2d.h"              // dj_arcs2d
#include "../c/diagram2d.h"           // dj_diagram2d_node
#include "../c/look2d.h"              // dj_look2d
#include "./arcs2d_options.hpp"       // DArcs2DOptions
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint32_t
// std
#include <cstddef>  // NULL
#include <utility>  // std::swap
#include <vector>  // std::vector


NS_DJINTERP
namespace render2d
{


//==============================================================================
// 1.  A ROW
//==============================================================================

// 1.1    The type
//------------------------------------------------------------------------------
// 1.1.1
// DArcs2D
//   class: a row of things and its arcs: the C one, which frees its order.
class DArcs2D : public ::dj_arcs2d
{
public:
    /**
     * @brief Begins with nothing in the row.
     */
    DArcs2D() D_NOEXCEPT
        : ::dj_arcs2d()
    {}

    DArcs2D(const DArcs2D&)            = delete;
    DArcs2D& operator=(const DArcs2D&) = delete;

    /**
     * @brief Takes the memory of another row, leaving it empty.
     *
     * @param[in,out] _other  the other.
     */
    DArcs2D(
        DArcs2D&& _other
    ) D_NOEXCEPT
    {
        static_cast< ::dj_arcs2d&>(*this) = ::dj_arcs2d();
        swap(_other);
    }

    /**
     * @brief Frees the row.
     */
    ~DArcs2D()
    {
        ::d_arcs2d_release(this);
    }

    /**
     * @brief Takes the memory of another row, giving it this one's.
     *
     * @param[in,out] _other  the other.
     * @return this row.
     */
    DArcs2D& operator=(
        DArcs2D&& _other
    ) D_NOEXCEPT
    {
        swap(_other);

        return *this;
    }

    /**
     * @brief Exchanges two rows.
     *
     * @param[in,out] _other  the other.
     */
    void swap(
        DArcs2D& _other
    ) D_NOEXCEPT
    {
        std::swap(static_cast< ::dj_arcs2d&>(*this),
                  static_cast< ::dj_arcs2d&>(_other));

        return;
    }

    /**
     * @brief Lays a row of things out, with its arcs.
     *
     * @param[in,out] _nodes    the things, which outlive it; receives where
     *                          each is, and how large.
     * @param[in]     _links    the lines, likewise.
     * @param[in]     _look     what it looks like, for how large its names are.
     * @param[in]     _options  how it is drawn.
     * @param[in]     _order    which thing is at each place, each of them once;
     *                          NULL for as they are given.
     * @return `true`, or `false` without memory.
     */
    D_NODISCARD
    bool lay(
        std::vector< ::dj_diagram2d_node>&       _nodes,
        const std::vector< ::dj_diagram2d_link>& _links,
        const ::dj_look2d&                       _look,
        const ::dj_arcs2d_options&               _options = DArcs2DOptions(),
        const std::vector<re_std::uint32_t>*     _order   = NULL
    ) D_NOEXCEPT
    {
        const re_std::uint32_t nodes_there =
            static_cast<re_std::uint32_t>(_nodes.size());
        const re_std::uint32_t links_there =
            static_cast<re_std::uint32_t>(_links.size());

        ::d_arcs2d_release(this);

        return ::d_arcs2d_lay(this,
                              _nodes.data(),
                              nodes_there,
                              _links.data(),
                              links_there,
                              (_order != NULL) ? _order->data() : NULL,
                              &_look,
                              &_options);
    }

    /**
     * @brief Draws a row.
     *
     * @param[in,out] _scene  the scene.
     * @param[in]     _look   what it looks like.
     * @return this row.
     */
    const DArcs2D& draw(
        ::dj_scene2d&      _scene,
        const ::dj_look2d& _look
    ) const
    {
        ::d_arcs2d_draw(this,
                        &_look,
                        &_scene);

        return *this;
    }
};

static_assert(sizeof(DArcs2D) == sizeof( ::dj_arcs2d),
              "a DArcs2D is the C struct and adds nothing to it");

}  // namespace render2d
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_RENDER_ARCS2D_HPP
