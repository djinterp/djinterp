/*******************************************************************************
* djinterp [render]                                                diagram2d.hpp
*
* Things and the lines between them, laid out and drawn: c/diagram2d.h's and
* c/diagram2d_draw.h's.
*   A DDiagram2D is a dj_diagram2d with nothing added, of a program's own rows
* of C nodes and links: a DDiagram2DNode and a DDiagram2DLink are those, begun
* with what each needs, and go into the rows as they are.
*
* HOW TO USE
* ----------
*     std::vector< ::dj_diagram2d_node> nodes;
*     std::vector< ::dj_diagram2d_link> links;
*
*     nodes.push_back(DDiagram2DNode("read", red));
*     nodes.push_back(DDiagram2DNode("write"));
*     links.push_back(DDiagram2DLink(0u, 1u, line).say("lines"));
*
*     DDiagram2D diagram(nodes, links);
*
*     if (diagram.lay())
*     {
*         scene.shows({ diagram.box.x0, diagram.box.y0 },
*                     { diagram.box.x1 - diagram.box.x0,
*                       diagram.box.y1 - diagram.box.y0 });
*         diagram.draw(scene, look);
*     }
*
* OPTIONS
* -------
*   DDiagram2DOptions, in diagram2d_options.hpp.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++11 it is empty; what uses it
* links the module's C side.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/render/cpp/diagram2d.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  ROWS
    ----
    1.  What a diagram is of
         1.  DDiagram2DNode
         2.  DDiagram2DLink
2.  DIAGRAMS
    --------
    1.  The types
         1.  DDiagram2DWire
         2.  DDiagram2D
*/

#ifndef DJINTERP_RENDER_DIAGRAM2D_HPP
#define DJINTERP_RENDER_DIAGRAM2D_HPP 1

// a CPP11 module: below its floor this file is empty, rather than an error
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../../../cpp/djinterp.hpp"  // framework root
#include "../c/affine2d.h"            // dj_point2d
#include "../c/diagram2d.h"           // dj_diagram2d
#include "../c/diagram2d_draw.h"      // d_diagram2d_draw
#include "../c/look2d.h"              // dj_look2d
#include "../c/path2d.h"              // d_path2d_release
#include "../c/scene2d.h"             // dj_scene2d
#include "./diagram2d_options.hpp"    // DDiagram2DOptions
#include "./scene2d.hpp"              // DScene2DRef
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint32_t
// std
#include <cstddef>  // NULL
#include <utility>  // std::swap
#include <vector>   // std::vector


NS_DJINTERP
namespace render2d
{


//==============================================================================
// 1.  ROWS
//==============================================================================

// 1.1    What a diagram is of
//------------------------------------------------------------------------------
// 1.1.1
// DDiagram2DNode
//   struct: a thing: the C one, begun with nothing but a label.
struct DDiagram2DNode : public ::dj_diagram2d_node
{
    /**
     * @brief Makes a node, to be placed and measured with the rest.
     *
     * @param[in] _label  the label, which outlives the diagram.
     * @param[in] _paint  its own colour, if it has one.
     */
    explicit
    DDiagram2DNode(
        const char*               _label,
        const ::dj_scene2d_paint& _paint = ::d_scene2d_paint_none()
    ) D_NOEXCEPT
        : ::dj_diagram2d_node(::d_diagram2d_node_of(_label,
                                                     _paint))
    {}

    /**
     * @brief Says how much it weighs among the others.
     *
     * @param[in] _weight  it; 0 or more.
     * @return this node.
     */
    DDiagram2DNode& weigh(
        double _weight
    ) D_NOEXCEPT
    {
        weight = _weight;

        return *this;
    }

    /**
     * @brief Puts it somewhere, where it stays.
     *
     * @param[in] _at  where its middle is.
     * @return this node.
     */
    DDiagram2DNode& put(
        const ::dj_point2d& _at
    ) D_NOEXCEPT
    {
        at     = _at;
        placed = true;

        return *this;
    }

    /**
     * @brief Gives it a size of its own.
     *
     * @param[in] _width   how wide it is.
     * @param[in] _height  how high.
     * @return this node.
     */
    DDiagram2DNode& size(
        double _width,
        double _height
    ) D_NOEXCEPT
    {
        half.x = _width / 2.0;
        half.y = _height / 2.0;

        return *this;
    }

    /**
     * @brief Says what it is called in a scene.
     *
     * @param[in] _ref  it.
     * @return this node.
     */
    DDiagram2DNode& name(
        re_std::uint32_t _ref
    ) D_NOEXCEPT
    {
        ref = _ref;

        return *this;
    }
};

// 1.1.2
// DDiagram2DLink
//   struct: a line from one thing to another: the C one, begun with nothing on
// it.
struct DDiagram2DLink : public ::dj_diagram2d_link
{
    /**
     * @brief Makes a link.
     *
     * @param[in] _from    the number of the node it goes from.
     * @param[in] _to      of the one it goes to.
     * @param[in] _stroke  its line.
     */
    DDiagram2DLink(
        re_std::uint32_t           _from,
        re_std::uint32_t           _to,
        const ::dj_scene2d_stroke& _stroke
    ) D_NOEXCEPT
        : ::dj_diagram2d_link(::d_diagram2d_link_of(_from,
                                                     _to,
                                                     _stroke))
    {}

    /**
     * @brief Writes something on it.
     *
     * @param[in] _label  it, which outlives the diagram.
     * @return this link.
     */
    DDiagram2DLink& say(
        const char* _label
    ) D_NOEXCEPT
    {
        label = _label;

        return *this;
    }

    /**
     * @brief Says what it is called in a scene.
     *
     * @param[in] _ref  it.
     * @return this link.
     */
    DDiagram2DLink& name(
        re_std::uint32_t _ref
    ) D_NOEXCEPT
    {
        ref = _ref;

        return *this;
    }
};

static_assert(sizeof(DDiagram2DNode) == sizeof( ::dj_diagram2d_node),
              "a DDiagram2DNode is the C struct and adds nothing to it");
static_assert(sizeof(DDiagram2DLink) == sizeof( ::dj_diagram2d_link),
              "a DDiagram2DLink is the C struct and adds nothing to it");


//==============================================================================
// 2.  DIAGRAMS
//==============================================================================

// 2.1    The types
//------------------------------------------------------------------------------
// 2.1.1
// DDiagram2DWire
//   class: a link as it is drawn: the C one, which frees its path.
class DDiagram2DWire : public ::dj_diagram2d_wire
{
public:
    /**
     * @brief Makes the line of a link.
     *
     * @param[in] _diagram  the diagram, laid out.
     * @param[in] _link     the link's number.
     */
    DDiagram2DWire(
        const ::dj_diagram2d& _diagram,
        re_std::uint32_t      _link
    ) D_NOEXCEPT
    {
        ::d_diagram2d_wire(&_diagram,
                           _link,
                           this);
    }

    DDiagram2DWire(const DDiagram2DWire&)            = delete;
    DDiagram2DWire& operator=(const DDiagram2DWire&) = delete;

    /**
     * @brief Takes the memory of another line, leaving it empty.
     *
     * @param[in,out] _other  the other.
     */
    DDiagram2DWire(
        DDiagram2DWire&& _other
    ) D_NOEXCEPT
        : ::dj_diagram2d_wire(static_cast<const ::dj_diagram2d_wire&>(_other))
    {
        ::d_path2d_init(&_other.path);
    }

    /**
     * @brief Frees the line.
     */
    ~DDiagram2DWire()
    {
        ::d_path2d_release(&path);
    }

    /**
     * @brief Takes the memory of another line, giving it this one's.
     *
     * @param[in,out] _other  the other.
     * @return this line.
     */
    DDiagram2DWire& operator=(
        DDiagram2DWire&& _other
    ) D_NOEXCEPT
    {
        swap(_other);

        return *this;
    }

    /**
     * @brief Exchanges two lines.
     *
     * @param[in,out] _other  the other.
     */
    void swap(
        DDiagram2DWire& _other
    ) D_NOEXCEPT
    {
        std::swap(static_cast< ::dj_diagram2d_wire&>(*this),
                  static_cast< ::dj_diagram2d_wire&>(_other));

        return;
    }
};

// 2.1.2
// DDiagram2D
//   class: a diagram of a program's own rows: the C one, which frees what the
// layout found.
class DDiagram2D : public ::dj_diagram2d
{
public:
    /**
     * @brief Begins a diagram.
     *
     * @param[in,out] _nodes    the nodes, which outlive it and are not added to
     *                          while it is there; where each is is written in
     *                          them.
     * @param[in,out] _links    the links, likewise.
     * @param[in]     _options  how it is laid out.
     */
    DDiagram2D(
        std::vector< ::dj_diagram2d_node>& _nodes,
        std::vector< ::dj_diagram2d_link>& _links,
        const ::dj_diagram2d_options&      _options = DDiagram2DOptions()
    ) D_NOEXCEPT
    {
        ::d_diagram2d_init(this,
                           _nodes.data(),
                           static_cast<re_std::uint32_t>(_nodes.size()),
                           _links.data(),
                           static_cast<re_std::uint32_t>(_links.size()),
                           &_options);
    }

    DDiagram2D(const DDiagram2D&)            = delete;
    DDiagram2D& operator=(const DDiagram2D&) = delete;

    /**
     * @brief Takes what another diagram found, leaving it to be laid out again.
     *
     * @param[in,out] _other  the other.
     */
    DDiagram2D(
        DDiagram2D&& _other
    ) D_NOEXCEPT
        : ::dj_diagram2d(static_cast<const ::dj_diagram2d&>(_other))
    {
        _other.layout = NULL;
    }

    /**
     * @brief Frees the diagram; its rows stay.
     */
    ~DDiagram2D()
    {
        ::d_diagram2d_release(this);
    }

    /**
     * @brief Takes what another diagram found, giving it this one's.
     *
     * @param[in,out] _other  the other.
     * @return this diagram.
     */
    DDiagram2D& operator=(
        DDiagram2D&& _other
    ) D_NOEXCEPT
    {
        swap(_other);

        return *this;
    }

    /**
     * @brief Exchanges two diagrams.
     *
     * @param[in,out] _other  the other.
     */
    void swap(
        DDiagram2D& _other
    ) D_NOEXCEPT
    {
        std::swap(static_cast< ::dj_diagram2d&>(*this),
                  static_cast< ::dj_diagram2d&>(_other));

        return;
    }

    /**
     * @brief Places the nodes that nobody has placed, says how every link goes,
     *        and finds room for the words.
     *
     * @return `true`, or `false` without memory.
     */
    D_NODISCARD
    bool lay() D_NOEXCEPT
    {
        return ::d_diagram2d_lay(this);
    }

    /**
     * @brief The line of a link.
     *
     * @param[in] _link  the link's number.
     * @return it.
     */
    D_NODISCARD
    DDiagram2DWire wire(
        re_std::uint32_t _link
    ) const D_NOEXCEPT
    {
        return DDiagram2DWire(*this,
                              _link);
    }

    /**
     * @brief Draws all of it: the links, their words, and then the nodes.
     *
     * @param[in,out] _scene  the scene.
     * @param[in]     _look   what it looks like.
     * @return this diagram.
     */
    const DDiagram2D& draw(
        ::dj_scene2d&      _scene,
        const ::dj_look2d& _look
    ) const
    {
        ::d_diagram2d_draw(this,
                           &_look,
                           &_scene);

        return *this;
    }

    /**
     * @brief What a node nobody has picked is lined with.
     *
     * @param[in] _node  the node's number.
     * @param[in] _look  what it looks like.
     * @return the line.
     */
    D_NODISCARD
    DScene2DStroke outline(
        re_std::uint32_t   _node,
        const ::dj_look2d& _look
    ) const D_NOEXCEPT
    {
        return DScene2DStroke(::d_diagram2d_outline(this,
                                                    _node,
                                                    &_look));
    }

    /**
     * @brief Draws a dot, or a box without its words, about 0, 0: in a group at
     *        the middle of the node.
     *
     * @param[in,out] _scene   the scene.
     * @param[in]     _node    the node's number.
     * @param[in]     _look    what it looks like.
     * @param[in]     _stroke  its line: the outline, or another for one that is
     *                         picked.
     * @return a handle on it.
     */
    DScene2DRef draw_body(
        ::dj_scene2d&              _scene,
        re_std::uint32_t           _node,
        const ::dj_look2d&         _look,
        const ::dj_scene2d_stroke& _stroke
    ) const
    {
        return DScene2DRef(_scene,
                           ::d_diagram2d_draw_body(this,
                                                   _node,
                                                   &_look,
                                                   _stroke,
                                                   &_scene));
    }

    /**
     * @brief Draws the words of a node, in the same group.
     *
     * @param[in,out] _scene  the scene.
     * @param[in]     _node   the node's number.
     * @param[in]     _look   what it looks like.
     * @return `true`; `false` for those that have no room.
     */
    bool draw_label(
        ::dj_scene2d&      _scene,
        re_std::uint32_t   _node,
        const ::dj_look2d& _look
    ) const
    {
        return (::d_diagram2d_draw_label(this,
                                         _node,
                                         &_look,
                                         &_scene) != NULL);
    }

    /**
     * @brief Draws the words of a link, in a group of their own at the middle
     *        of its line.
     *
     * @param[in,out] _scene  the scene.
     * @param[in]     _link   the link's number.
     * @param[in]     _look   what it looks like.
     * @param[in]     _ref    what their group is called.
     * @return `true`; `false` for a link with none, or no room for them.
     */
    bool draw_words(
        ::dj_scene2d&      _scene,
        re_std::uint32_t   _link,
        const ::dj_look2d& _look,
        re_std::uint32_t   _ref   = 0u
    ) const
    {
        return (::d_diagram2d_draw_words(this,
                                         _link,
                                         &_look,
                                         _ref,
                                         &_scene) != NULL);
    }
};

static_assert(sizeof(DDiagram2DWire) == sizeof( ::dj_diagram2d_wire),
              "a DDiagram2DWire is the C struct and adds nothing to it");
static_assert(sizeof(DDiagram2D) == sizeof( ::dj_diagram2d),
              "a DDiagram2D is the C struct and adds nothing to it");

}  // namespace render2d
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_RENDER_DIAGRAM2D_HPP
