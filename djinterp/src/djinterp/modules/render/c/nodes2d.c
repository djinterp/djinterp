/*******************************************************************************
* djinterp [render]                                                    nodes2d.c
*
*   Nodes measured and laid out, and where their links end (nodes2d.h).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/render/c/nodes2d.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/render/c/nodes2d.h"  // its header
// std
#include <math.h>    // fmax, fmin
#include <string.h>  // strlen
// djinterp
#include "../../../../../inc/djinterp/c/container/graph/graph_layout_options.h"  // dj_graph_layout_options
#include "../../../../../inc/djinterp/modules/render/c/nodes2d_tidy.h"  // d_nodes2d_tidy
#include "../../../../../inc/djinterp/modules/render/c/path2d_shapes.h"  // d_path2d_add_flow
#include "../../../../../inc/djinterp/modules/render/c/text2d.h"  // d_text2d_width


//==============================================================================
// 1.  LAYING THEM OUT
//==============================================================================

/*
d_nodes2d_init
  They hold no memory.
*/
void
d_nodes2d_init(
    struct dj_nodes2d*               _out,
    struct dj_nodes2d_node*          _nodes,
    uint32_t                         _node_count,
    struct dj_nodes2d_link*          _links,
    uint32_t                         _link_count,
    struct dj_nodes2d_frame*         _frames,
    uint32_t                         _frame_count,
    const struct dj_nodes2d_options* _options
)
{
    if (_options)
    {
        _out->how = *_options;
    }
    else
    {
        d_nodes2d_options_init(&_out->how);
    }

    _out->nodes       = _nodes;
    _out->node_count  = _node_count;
    _out->links       = _links;
    _out->link_count  = _link_count;
    _out->frames      = _frames;
    _out->frame_count = _frame_count;
    _out->box         = d_rect2d_none();

    return;
}

// PILL_HEIGHT, PILL_TEXT, PILL_SIDES, FRAME_PAD, FRAME_TOP
//   constants: how high a pill is, how large its name, and the room beside
// that; how much room a frame has about its nodes, and above them for its name.
#define PILL_HEIGHT 34.0
#define PILL_TEXT   13.0
#define PILL_SIDES  44.0
#define FRAME_PAD   18.0
#define FRAME_TOP   40.0

/**
 * @brief How high a row is by itself.
 *
 * @param[in] _sizes  the sizes.
 * @param[in] _form   what it shows.
 * @return it.
 */
static
double
d_internal_nodes2d_high(
    const struct dj_nodes2d_sizes* _sizes,
    enum dj_nodes2d_form           _form
)
{
    const double more =
        (_form == D_NODES2D_FORM_MENU)
        ? 2.0
        : (_form == D_NODES2D_FORM_PART)
        ? -2.0
        : 0.0;

    return _sizes->row + more;
}

/**
 * @brief Says how high a node's rows are and how far down, and where the
 *        sockets stand at them.
 *
 * @param[in]     _sizes  the sizes.
 * @param[in,out] _node   the node, how wide it is known.
 */
static
void
d_internal_nodes2d_open(
    const struct dj_nodes2d_sizes* _sizes,
    struct dj_nodes2d_node*        _node
)
{
    double y = _sizes->header + _sizes->pad_top;

    for (uint32_t at = 0u; at < _node->row_count; ++at)
    {
        _node->rows[at].height = d_internal_nodes2d_high(_sizes,
                                                         _node->rows[at].form);
    }

    // links that end one under another need more room
    for (uint32_t at = 0u; at < _node->socket_count; ++at)
    {
        const struct dj_nodes2d_socket* socket = &_node->sockets[at];

        if ( (socket->shape == D_NODES2D_SHAPE_PILL) &&
             (socket->row < _node->row_count) )
        {
            _node->rows[socket->row].height += 8.0;
        }
    }

    for (uint32_t at = 0u; at < _node->row_count; ++at)
    {
        struct dj_nodes2d_row* row  = &_node->rows[at];
        const bool             part = (row->form == D_NODES2D_FORM_PART);
        const bool             last =
            ( (part) &&
              ( ((at + 1u) == _node->row_count) ||
                (row[1].form != D_NODES2D_FORM_PART) ) );

        row->y = y;
        y     += row->height + ((last) ? 3.0 : 0.0);
    }

    for (uint32_t at = 0u; at < _node->socket_count; ++at)
    {
        struct dj_nodes2d_socket*    socket = &_node->sockets[at];
        const struct dj_nodes2d_row* row    =
            (socket->row < _node->row_count) ? &_node->rows[socket->row] : NULL;

        socket->at.x = (socket->output) ? _node->size.x : 0.0;
        socket->at.y =
            (row) ? (row->y + (row->height / 2.0)) : (_sizes->header / 2.0);
    }

    _node->size.y = y + _sizes->pad_bottom;

    return;
}

/**
 * @brief Puts the sockets of each side of a node close together, about the
 *        middle of its height.
 *
 * @param[in,out] _node  the node, its size known.
 * @param[in]     _room  how much of its height they have; 0 for all at one
 *                       place.
 */
static
void
d_internal_nodes2d_shut(
    struct dj_nodes2d_node* _node,
    double                  _room
)
{
    uint32_t counts[2] = { 0u, 0u };
    uint32_t before[2] = { 0u, 0u };

    for (uint32_t at = 0u; at < _node->socket_count; ++at)
    {
        counts[(_node->sockets[at].output) ? 1 : 0] += 1u;
    }

    for (uint32_t at = 0u; at < _node->socket_count; ++at)
    {
        struct dj_nodes2d_socket* socket = &_node->sockets[at];
        const int                 side   = (socket->output) ? 1 : 0;
        const double              more   = (double)counts[side] - 1.0;
        const double              off    = (double)before[side] - (more / 2.0);
        const double              apart  = fmin(4.0,
                                                fmax(_room,
                                                     0.0) / fmax(more,
                                                                 1.0));

        socket->at.x  = (socket->output) ? _node->size.x : 0.0;
        socket->at.y  = (_node->size.y / 2.0) + (off * apart);
        before[side] += 1u;
    }

    return;
}

/*
d_nodes2d_measure
  A node at a time, and then how many links each socket has.
*/
void
d_nodes2d_measure(
    struct dj_nodes2d* _nodes
)
{
    const struct dj_nodes2d_sizes* sizes = &_nodes->how.sizes;

    for (uint32_t at = 0u; at < _nodes->node_count; ++at)
    {
        struct dj_nodes2d_node* node = &_nodes->nodes[at];

        for (uint32_t each = 0u; each < node->socket_count; ++each)
        {
            node->sockets[each].links = 0u;
        }

        if (_nodes->how.pills)
        {
            node->size.x = d_text2d_width(node->label,
                                          strlen(node->label),
                                          PILL_TEXT,
                                          600) + PILL_SIDES;
            node->size.y = PILL_HEIGHT;
            d_internal_nodes2d_shut(node,
                                    0.0);

            continue;
        }

        node->size.x = (node->width > 0.0) ? node->width : sizes->width;
        node->size.y = sizes->header;

        if ( (node->shut) ||
             ( (node->row_count == 0u) &&
               (node->socket_count == 0u) ) )
        {
            d_internal_nodes2d_shut(node,
                                    sizes->header - (sizes->socket * 2.0));
        }
        else
        {
            d_internal_nodes2d_open(sizes,
                                    node);
        }
    }

    for (uint32_t at = 0u; at < _nodes->link_count; ++at)
    {
        struct dj_nodes2d_link*   link = &_nodes->links[at];
        struct dj_nodes2d_socket* from = d_nodes2d_socket_at(_nodes,
                                                             link->from,
                                                             link->from_socket);
        struct dj_nodes2d_socket* to   = d_nodes2d_socket_at(_nodes,
                                                             link->to,
                                                             link->to_socket);

        link->before = (to) ? to->links : 0u;

        if (from)
        {
            from->links += 1u;
        }

        if (to)
        {
            to->links += 1u;
        }
    }

    return;
}

/*
d_nodes2d_lay
  By nodes2d_tidy.h, and then the lines between them.
*/
bool
d_nodes2d_lay(
    struct dj_nodes2d* _nodes
)
{
    struct dj_graph_layout_options options;  // filled before they are read
    struct dj_path2d               line;
    bool                           whole = false;

    d_nodes2d_measure(_nodes);

    if (_nodes->how.layout == D_NODES2D_LAYOUT_LAYERED)
    {
        d_graph_layout_options_init(&options);
        options.layer_gap = _nodes->how.column_gap;
        options.gap       = _nodes->how.node_gap;
        whole             = d_nodes2d_arrange(_nodes,
                                              &options);
    }
    else
    {
        whole = d_nodes2d_tidy(_nodes);
    }

    _nodes->box = d_rect2d_none();

    for (uint32_t at = 0u; at < _nodes->node_count; ++at)
    {
        _nodes->box = d_rect2d_join(_nodes->box,
                                    d_nodes2d_node_box(&_nodes->nodes[at]));
    }

    for (uint32_t at = 0u; at < _nodes->frame_count; ++at)
    {
        _nodes->box = d_rect2d_join(_nodes->box,
                                    d_nodes2d_frame_box(_nodes,
                                                        at));
    }

    // a link that runs back reaches past the nodes it is between
    d_path2d_init(&line);

    for (uint32_t at = 0u; at < _nodes->link_count; ++at)
    {
        struct dj_point2d from;  // filled before they are read
        struct dj_point2d to;

        d_nodes2d_ends(_nodes,
                       at,
                       &from,
                       &to);
        d_path2d_clear(&line);
        d_nodes2d_add_link(&_nodes->how,
                           from,
                           to,
                           &line);
        _nodes->box = d_rect2d_join(_nodes->box,
                                    d_path2d_bounds(&line));
        whole       = ( (whole) &&
                        (d_path2d_is_whole(&line)) );
    }

    d_path2d_release(&line);

    return whole;
}

/*
d_nodes2d_frame_box
  All of theirs.
*/
struct dj_rect2d
d_nodes2d_frame_box(
    const struct dj_nodes2d* _nodes,
    uint32_t                 _frame
)
{
    struct dj_rect2d box = d_rect2d_none();

    for (uint32_t at = 0u; at < _nodes->node_count; ++at)
    {
        if (_nodes->nodes[at].frame == _frame)
        {
            box = d_rect2d_join(box,
                                d_nodes2d_node_box(&_nodes->nodes[at]));
        }
    }

    if (!d_rect2d_is_none(box))
    {
        box.x0 -= FRAME_PAD;
        box.y0 -= FRAME_TOP;
        box.x1 += FRAME_PAD;
        box.y1 += FRAME_PAD;
    }

    return box;
}

/*
d_nodes2d_point
  The node's corner, and the socket's place on it.
*/
struct dj_point2d
d_nodes2d_point(
    const struct dj_nodes2d* _nodes,
    uint32_t                 _node,
    uint32_t                 _socket
)
{
    const struct dj_nodes2d_socket* socket = d_nodes2d_socket_at(_nodes,
                                                                 _node,
                                                                 _socket);
    struct dj_point2d               point  = _nodes->nodes[_node].at;

    if (socket)
    {
        point.x += socket->at.x;
        point.y += socket->at.y;
    }

    return point;
}

/*
d_nodes2d_ends
  At their sockets.
*/
void
d_nodes2d_ends(
    const struct dj_nodes2d* _nodes,
    uint32_t                 _link,
    struct dj_point2d*       _from,
    struct dj_point2d*       _to
)
{
    const struct dj_nodes2d_link*   link = &_nodes->links[_link];
    const struct dj_nodes2d_socket* to   = d_nodes2d_socket_at(_nodes,
                                                               link->to,
                                                               link->to_socket);

    *_from = d_nodes2d_point(_nodes,
                             link->from,
                             link->from_socket);
    *_to   = d_nodes2d_point(_nodes,
                             link->to,
                             link->to_socket);

    if ( (to)                                 &&
         (to->shape == D_NODES2D_SHAPE_PILL)  &&
         (to->links > 1u)                     &&
         (!_nodes->nodes[link->to].shut)      &&
         (!_nodes->how.pills) )
    {
        const double span = _nodes->how.sizes.row - 10.0;

        _to->y +=
            (-span / 2.0) + ((span * link->before) / (double)(to->links - 1u));
    }

    return;
}

/*
d_nodes2d_add_link
  One curve.
*/
void
d_nodes2d_add_link(
    const struct dj_nodes2d_options* _options,
    struct dj_point2d                _from,
    struct dj_point2d                _to,
    struct dj_path2d*                _path
)
{
    const struct dj_point2d level = { 1.0, 0.0 };

    d_path2d_move_to(_path,
                     _from.x,
                     _from.y);

    if (_options->straight)
    {
        d_path2d_line_to(_path,
                         _to.x,
                         _to.y);

        return;
    }

    // one that runs backwards, or barely across, still leaves its socket level:
    // its handles are never shorter than this
    d_path2d_add_flow(_path,
                      _from,
                      _to,
                      level,
                      _options->sizes.curving,
                      40.0);

    return;
}
