/*******************************************************************************
* djinterp [render]                                                  nodes2d.hpp
*
* Nodes with sockets, laid out and drawn: c/nodes2d.h's, c/nodes2d_tidy.h's and
* c/nodes2d_draw.h's.
*   A DNodes2D is a dj_nodes2d with nothing added, of a program's own rows of C
* nodes and links: a DNodes2DNode and those it is made of are begun with what
* each needs, and go into the rows as they are.
*
* HOW TO USE
* ----------
*     std::vector< ::dj_nodes2d_row>    rows;
*     std::vector< ::dj_nodes2d_socket> sockets;
*     std::vector< ::dj_nodes2d_node>   nodes;
*     std::vector< ::dj_nodes2d_link>   links;
*
*     rows.push_back(DNodes2DRow(D_NODES2D_FORM_OUTPUT, "Mesh"));
*     rows.push_back(DNodes2DRow(D_NODES2D_FORM_NUMBER, "Size").is("1.00 m"));
*     sockets.push_back(DNodes2DSocket(0u, true, green));
*     sockets.push_back(DNodes2DSocket(1u, false, grey));
*     nodes.push_back(DNodes2DNode("Cube", green).of(rows, sockets));
*     ...
*     links.push_back(DNodes2DLink(0u, 0u, 1u, 0u, green));
*
*     DNodes2D graph(nodes, links);
*
*     if (graph.lay())
*     {
*         graph.draw(scene, DNodes2DLook(look));
*     }
*
* OPTIONS
* -------
*   DNodes2DOptions, in nodes2d_options.hpp.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++11 it is empty; what uses it
* links the module's C side.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/render/cpp/nodes2d.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  ROWS
    ----
    1.  What nodes are made of
         1.  DNodes2DRow
         2.  DNodes2DSocket
         3.  DNodes2DNode
         4.  DNodes2DLink
2.  NODES
    -----
    1.  Their look
         1.  DNodes2DLook
    2.  All of them
         1.  DNodes2D
         2.  nodes2d_canvas
*/

#ifndef DJINTERP_RENDER_NODES2D_HPP
#define DJINTERP_RENDER_NODES2D_HPP 1

// a CPP11 module: below its floor this file is empty, rather than an error
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../../../c/container/graph/graph_layout_options.h"  // dj_graph_layout_options
#include "../../../cpp/djinterp.hpp"                          // framework root
#include "../c/affine2d.h"                                    // dj_rect2d
#include "../c/look2d.h"                                      // dj_look2d
#include "../c/nodes2d.h"                                     // dj_nodes2d
#include "../c/nodes2d_draw.h"                                // d_nodes2d_draw
#include "../c/nodes2d_tidy.h"                                // d_nodes2d_tidy
#include "../c/scene2d.h"                                     // dj_scene2d
#include "./nodes2d_options.hpp"                              // DNodes2DOptions
#include "./path2d.hpp"                                       // DPath2D
#include "./point2d.hpp"                                      // DPoint2D
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint32_t
// std
#include <cstddef>  // NULL
#include <vector>   // std::vector


NS_DJINTERP
namespace render2d
{


//==============================================================================
// 1.  ROWS
//==============================================================================

// 1.1    What nodes are made of
//------------------------------------------------------------------------------
// 1.1.1
// DNodes2DRow
//   struct: a row of a node: the C one, begun with nothing but a name.
struct DNodes2DRow : public ::dj_nodes2d_row
{
    /**
     * @brief Makes a row.
     *
     * @param[in] _form   what it shows.
     * @param[in] _label  its name, which outlives the nodes.
     */
    DNodes2DRow(
        ::dj_nodes2d_form _form,
        const char*       _label
    ) D_NOEXCEPT
        : ::dj_nodes2d_row(::d_nodes2d_row_of(_form,
                                              _label))
    {}

    /**
     * @brief Says what it shows, as it is written.
     *
     * @param[in] _value  it, which outlives the nodes.
     * @param[in] _share  how full a slider is, 0 to 1.
     * @return this row.
     */
    DNodes2DRow& is(
        const char* _value,
        double      _share = 0.0
    ) D_NOEXCEPT
    {
        value = _value;
        share = _share;

        return *this;
    }

    /**
     * @brief Says whether a truth is one.
     *
     * @param[in] _on  whether it is.
     * @return this row.
     */
    DNodes2DRow& is(
        bool _on
    ) D_NOEXCEPT
    {
        on = _on;

        return *this;
    }

    /**
     * @brief Says what colour it shows.
     *
     * @param[in] _color  it.
     * @return this row.
     */
    DNodes2DRow& is(
        const ::dj_color_rgba_u8& _color
    ) D_NOEXCEPT
    {
        color = _color;

        return *this;
    }

    /**
     * @brief Says what its value is called in a scene.
     *
     * @param[in] _ref  it.
     * @param[in] _bar  and what a slider's bar is.
     * @return this row.
     */
    DNodes2DRow& name(
        re_std::uint32_t _ref,
        re_std::uint32_t _bar = 0u
    ) D_NOEXCEPT
    {
        ref = _ref;
        bar = _bar;

        return *this;
    }
};

// 1.1.2
// DNodes2DSocket
//   struct: a socket: the C one, begun for one value.
struct DNodes2DSocket : public ::dj_nodes2d_socket
{
    /**
     * @brief Makes a socket.
     *
     * @param[in] _row     which of its node's rows it stands at.
     * @param[in] _output  whether it is at the right, and links leave it.
     * @param[in] _paint   what goes through it.
     */
    DNodes2DSocket(
        re_std::uint32_t          _row,
        bool                      _output,
        const ::dj_scene2d_paint& _paint
    ) D_NOEXCEPT
        : ::dj_nodes2d_socket(::d_nodes2d_socket_of(_row,
                                                      _output,
                                                      _paint))
    {}

    /**
     * @brief Says what it takes.
     *
     * @param[in] _shape  by what it looks like.
     * @return this socket.
     */
    DNodes2DSocket& takes(
        ::dj_nodes2d_shape _shape
    ) D_NOEXCEPT
    {
        shape = _shape;

        return *this;
    }

    /**
     * @brief Says what it is called in a scene.
     *
     * @param[in] _ref  it.
     * @return this socket.
     */
    DNodes2DSocket& name(
        re_std::uint32_t _ref
    ) D_NOEXCEPT
    {
        ref = _ref;

        return *this;
    }
};

// 1.1.3
// DNodes2DNode
//   struct: a node: the C one, begun with no rows, and nowhere.
struct DNodes2DNode : public ::dj_nodes2d_node
{
    /**
     * @brief Makes a node.
     *
     * @param[in] _label  its name, which outlives it.
     * @param[in] _paint  its header's colour.
     */
    DNodes2DNode(
        const char*               _label,
        const ::dj_scene2d_paint& _paint
    ) D_NOEXCEPT
        : ::dj_nodes2d_node(::d_nodes2d_node_of(_label,
                                                _paint))
    {}

    /**
     * @brief Says what it is made of.
     *
     * @param[in] _rows     its rows, which outlive it and are not added to
     *                      while it is there.
     * @param[in] _sockets  its sockets, likewise.
     * @return this node.
     */
    DNodes2DNode& of(
        std::vector< ::dj_nodes2d_row>&    _rows,
        std::vector< ::dj_nodes2d_socket>& _sockets
    ) D_NOEXCEPT
    {
        rows         = _rows.data();
        row_count    = static_cast<re_std::uint32_t>(_rows.size());
        sockets      = _sockets.data();
        socket_count = static_cast<re_std::uint32_t>(_sockets.size());

        return *this;
    }

    /**
     * @brief Puts it somewhere, where it stays.
     *
     * @param[in] _at  where its near corner is.
     * @return this node.
     */
    DNodes2DNode& put(
        const ::dj_point2d& _at
    ) D_NOEXCEPT
    {
        at     = _at;
        placed = true;

        return *this;
    }

    /**
     * @brief Says that it is picked.
     *
     * @param[in] _active  whether it is the one picked last.
     * @return this node.
     */
    DNodes2DNode& pick(
        bool _active = false
    ) D_NOEXCEPT
    {
        picked = true;
        active = _active;

        return *this;
    }

    /**
     * @brief Puts it in a frame.
     *
     * @param[in] _frame  which.
     * @return this node.
     */
    DNodes2DNode& in(
        re_std::uint32_t _frame
    ) D_NOEXCEPT
    {
        frame = _frame;

        return *this;
    }

    /**
     * @brief Says what it is called in a scene.
     *
     * @param[in] _ref    it.
     * @param[in] _head   what its header is.
     * @param[in] _title  and its name.
     * @return this node.
     */
    DNodes2DNode& name(
        re_std::uint32_t _ref,
        re_std::uint32_t _head  = 0u,
        re_std::uint32_t _title = 0u
    ) D_NOEXCEPT
    {
        ref   = _ref;
        head  = _head;
        title = _title;

        return *this;
    }
};

// 1.1.4
// DNodes2DLink
//   struct: a link: the C one, begun with one colour all the way.
struct DNodes2DLink : public ::dj_nodes2d_link
{
    /**
     * @brief Makes a link from an output to an input.
     *
     * @param[in] _from         the number of the node it leaves.
     * @param[in] _from_socket  which of its sockets.
     * @param[in] _to           and of the one it reaches.
     * @param[in] _to_socket    which of its sockets.
     * @param[in] _paint        its colour.
     */
    DNodes2DLink(
        re_std::uint32_t          _from,
        re_std::uint32_t          _from_socket,
        re_std::uint32_t          _to,
        re_std::uint32_t          _to_socket,
        const ::dj_scene2d_paint& _paint
    ) D_NOEXCEPT
        : ::dj_nodes2d_link(::d_nodes2d_link_of(_from,
                                                  _from_socket,
                                                  _to,
                                                  _to_socket,
                                                  _paint))
    {}

    /**
     * @brief Says what colour it turns into on its way.
     *
     * @param[in] _end  it.
     * @return this link.
     */
    DNodes2DLink& into(
        const ::dj_scene2d_paint& _end
    ) D_NOEXCEPT
    {
        end = _end;

        return *this;
    }

    /**
     * @brief Says that it carries one for each of many things.
     *
     * @param[in] _dashed  whether it does.
     * @return this link.
     */
    DNodes2DLink& dash(
        bool _dashed = true
    ) D_NOEXCEPT
    {
        dashed = _dashed;

        return *this;
    }

    /**
     * @brief Says what it is called in a scene.
     *
     * @param[in] _ref    it.
     * @param[in] _under  what the line under it is.
     * @return this link.
     */
    DNodes2DLink& name(
        re_std::uint32_t _ref,
        re_std::uint32_t _under = 0u
    ) D_NOEXCEPT
    {
        ref   = _ref;
        under = _under;

        return *this;
    }
};

static_assert(sizeof(DNodes2DRow) == sizeof( ::dj_nodes2d_row),
              "a DNodes2DRow is the C struct and adds nothing to it");
static_assert(sizeof(DNodes2DSocket) == sizeof( ::dj_nodes2d_socket),
              "a DNodes2DSocket is the C struct and adds nothing to it");
static_assert(sizeof(DNodes2DNode) == sizeof( ::dj_nodes2d_node),
              "a DNodes2DNode is the C struct and adds nothing to it");
static_assert(sizeof(DNodes2DLink) == sizeof( ::dj_nodes2d_link),
              "a DNodes2DLink is the C struct and adds nothing to it");


//==============================================================================
// 2.  NODES
//==============================================================================

// 2.1    Their look
//------------------------------------------------------------------------------
// 2.1.1
// DNodes2DLook
//   struct: how nodes look: the C one, made from a picture's look.
struct DNodes2DLook : public ::dj_nodes2d_look
{
    /**
     * @brief Makes the look that goes with a picture's.
     *
     * @param[in] _look  the picture's look.
     */
    explicit
    DNodes2DLook(
        const ::dj_look2d& _look
    ) D_NOEXCEPT
        : ::dj_nodes2d_look(::d_nodes2d_look_of(&_look))
    {}
};

static_assert(sizeof(DNodes2DLook) == sizeof( ::dj_nodes2d_look),
              "a DNodes2DLook is the C struct and adds nothing to it");

// 2.2    All of them
//------------------------------------------------------------------------------
// 2.2.1
// DNodes2D
//   struct: nodes of a program's own rows, and what goes between them: the C
// one, which holds no memory and is copied as it is.
struct DNodes2D : public ::dj_nodes2d
{
    /**
     * @brief Begins nodes.
     *
     * @param[in,out] _nodes    the rows of them, which outlive them and are not
     *                          added to while they are there; what is found is
     *                          written in them.
     * @param[in,out] _links    the links, likewise.
     * @param[in]     _options  how they are laid out and shown.
     */
    DNodes2D(
        std::vector< ::dj_nodes2d_node>& _nodes,
        std::vector< ::dj_nodes2d_link>& _links,
        const ::dj_nodes2d_options&      _options = DNodes2DOptions()
    ) D_NOEXCEPT
    {
        ::d_nodes2d_init(this,
                         _nodes.data(),
                         static_cast<re_std::uint32_t>(_nodes.size()),
                         _links.data(),
                         static_cast<re_std::uint32_t>(_links.size()),
                         NULL,
                         0u,
                         &_options);
    }

    /**
     * @brief Says which frames there are.
     *
     * @param[in] _frames  them, which outlive the nodes.
     * @return these nodes.
     */
    DNodes2D& framed(
        std::vector< ::dj_nodes2d_frame>& _frames
    ) D_NOEXCEPT
    {
        frames      = _frames.data();
        frame_count = static_cast<re_std::uint32_t>(_frames.size());

        return *this;
    }

    /**
     * @brief Measures the nodes, gives those a place that nobody has placed,
     *        and says what all of it is in.
     *
     * @return `true`, or `false` without memory.
     */
    D_NODISCARD
    bool lay() D_NOEXCEPT
    {
        return ::d_nodes2d_lay(this);
    }

    /**
     * @brief Says how large every node is, and where its rows and its sockets
     *        are.
     *
     * @return these nodes.
     */
    DNodes2D& measure() D_NOEXCEPT
    {
        ::d_nodes2d_measure(this);

        return *this;
    }

    /**
     * @brief Places the nodes that nobody has placed in columns, once they are
     *        measured.
     *
     * @return `true`, or `false` without memory.
     */
    D_NODISCARD
    bool tidy() D_NOEXCEPT
    {
        return ::d_nodes2d_tidy(this);
    }

    /**
     * @brief Places the nodes that nobody has placed by one of a graph's
     *        layouts, once they are measured.
     *
     * @param[in] _options  which, and how.
     * @return `true`, or `false` without memory.
     */
    D_NODISCARD
    bool arrange(
        const ::dj_graph_layout_options& _options
    ) D_NOEXCEPT
    {
        return ::d_nodes2d_arrange(this,
                                   &_options);
    }

    /**
     * @brief The box about the nodes of a frame.
     *
     * @param[in] _frame  which frame.
     * @return it.
     */
    D_NODISCARD
    ::dj_rect2d frame_box(
        re_std::uint32_t _frame
    ) const D_NOEXCEPT
    {
        return ::d_nodes2d_frame_box(this,
                                     _frame);
    }

    /**
     * @brief Where a socket is.
     *
     * @param[in] _node    which node.
     * @param[in] _socket  which of its sockets.
     * @return it; the node's near corner where it has no such.
     */
    D_NODISCARD
    DPoint2D point(
        re_std::uint32_t _node,
        re_std::uint32_t _socket
    ) const D_NOEXCEPT
    {
        return DPoint2D(::d_nodes2d_point(this,
                                          _node,
                                          _socket));
    }

    /**
     * @brief The line of a link.
     *
     * @param[in] _link  which link.
     * @return it.
     */
    D_NODISCARD
    DPath2D line(
        re_std::uint32_t _link
    ) const
    {
        DPath2D      path;
        ::dj_point2d from;  // filled before they are read
        ::dj_point2d to;

        ::d_nodes2d_ends(this,
                         _link,
                         &from,
                         &to);
        ::d_nodes2d_add_link(&how,
                             from,
                             to,
                             &path);

        return path;
    }

    /**
     * @brief Draws all of it: the frames, the links and the nodes.
     *
     * @param[in,out] _scene  the scene.
     * @param[in]     _look   what they look like.
     * @return these nodes.
     */
    const DNodes2D& draw(
        ::dj_scene2d&            _scene,
        const ::dj_nodes2d_look& _look
    ) const
    {
        ::d_nodes2d_draw(this,
                         &_look,
                         &_scene);

        return *this;
    }

    /**
     * @brief Draws one node.
     *
     * @param[in,out] _scene  the scene.
     * @param[in]     _node   which.
     * @param[in]     _look   what they look like.
     * @return these nodes.
     */
    const DNodes2D& draw_node(
        ::dj_scene2d&            _scene,
        re_std::uint32_t         _node,
        const ::dj_nodes2d_look& _look
    ) const
    {
        ::d_nodes2d_draw_node(this,
                              _node,
                              &_look,
                              &_scene);

        return *this;
    }
};

static_assert(sizeof(DNodes2D) == sizeof( ::dj_nodes2d),
              "a DNodes2D is the C struct and adds nothing to it");
// 2.2.2
/**
 * @brief Draws a canvas, and a grid on it whose every fifth line is stronger.
 *
 * @param[in,out] _scene  the scene.
 * @param[in]     _look   what they look like.
 * @param[in]     _box    where it is.
 * @param[in]     _grid   what is on it.
 * @param[in]     _step   how far apart its lines are.
 * @param[in]     _ref    what it is called in the scene.
 */
inline
void
nodes2d_canvas(
    ::dj_scene2d&            _scene,
    const ::dj_nodes2d_look& _look,
    const ::dj_rect2d&       _box,
    ::dj_nodes2d_grid        _grid  = ::D_NODES2D_GRID_DOTS,
    double                   _step  = 25.0,
    re_std::uint32_t         _ref   = 0u
)
{
    ::d_nodes2d_draw_canvas(&_look,
                            _grid,
                            _step,
                            _box,
                            _ref,
                            &_scene);

    return;
}

}  // namespace render2d
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_RENDER_NODES2D_HPP
