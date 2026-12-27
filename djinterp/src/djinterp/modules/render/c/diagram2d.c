/*******************************************************************************
* djinterp [render]                                                  diagram2d.c
*
*   Where nodes and links go (diagram2d.h). Where the words go is in
* diagram2d_words.c.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/render/c/diagram2d.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.26
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/render/c/diagram2d.h"  // its header
// std
#include <math.h>    // HUGE_VAL, fabs, fmax, fmin, hypot, sqrt
#include <stddef.h>  // NULL, size_t
#include <stdlib.h>  // calloc, free
#include <string.h>  // strlen
// djinterp
#include "../../../../../inc/djinterp/c/container/container_codes.h"  // d_container_code
#include "../../../../../inc/djinterp/modules/render/c/path2d_shapes.h"  // d_path2d_add_flow
#include "../../../../../inc/djinterp/modules/render/c/text2d.h"  // d_text2d_width
#include "./diagram2d_words.h"  // d_diagram2d_internal_name


//==============================================================================
// 1.  LAYING IT OUT
//==============================================================================

/*
d_diagram2d_init
  Nothing is worked out yet.
*/
void
d_diagram2d_init(
    struct dj_diagram2d*               _out,
    struct dj_diagram2d_node*          _nodes,
    uint32_t                           _node_count,
    struct dj_diagram2d_link*          _links,
    uint32_t                           _link_count,
    const struct dj_diagram2d_options* _options
)
{
    if (_options)
    {
        _out->how = *_options;
    }
    else
    {
        d_diagram2d_options_init(&_out->how);
    }

    _out->nodes      = _nodes;
    _out->node_count = _node_count;
    _out->links      = _links;
    _out->link_count = _link_count;
    _out->layout     = NULL;
    _out->flows      = false;
    _out->way.x      = 0.0;
    _out->way.y      = 0.0;
    _out->box        = d_rect2d_none();

    return;
}

/*
d_diagram2d_release
  The layout.
*/
void
d_diagram2d_release(
    struct dj_diagram2d* _diagram
)
{
    d_graph_layout_free(_diagram->layout);
    _diagram->layout = NULL;

    return;
}

// PILL_HEIGHT, PILL_SIDE, DOT_LEAST, DOT_MORE, LOOP, BOW_MOST, BOW, CROWD, BARB
//   constants: how high a box is and the room at its ends; a dot's radius, and
// what the heaviest has more; how high a link to its own node goes; the most a
// link goes aside, for its length, how far apart those between the same two
// nodes go, and how many nodes in its way are too many to go round; and how far
// an arrow's barbs are from its line, in radians.
#define PILL_HEIGHT 30.0
#define PILL_SIDE   14.0
#define DOT_LEAST   6.0
#define DOT_MORE    14.0
#define LOOP        24.0
#define BOW_MOST    0.35
#define BOW         26.0
#define CROWD       8u
#define BARB        0.48

/**
 * @brief Says how large the nodes are that have no size: a box by its label, a
 *        dot by its weight.
 *
 * @param[in,out] _diagram  the diagram.
 */
static
void
d_internal_diagram2d_measure(
    struct dj_diagram2d* _diagram
)
{
    double heaviest = 0.0;

    for (uint32_t at = 0u; at < _diagram->node_count; ++at)
    {
        heaviest = fmax(heaviest,
                        _diagram->nodes[at].weight);
    }

    for (uint32_t at = 0u; at < _diagram->node_count; ++at)
    {
        struct dj_diagram2d_node* node   = &_diagram->nodes[at];
        const double              share  =
            (heaviest > 0.0) ? sqrt(node->weight / heaviest) : 0.0;
        const double              radius = DOT_LEAST + (share * DOT_MORE);
        const double              width  = d_text2d_width(node->label,
                                                          strlen(node->label),
                                                          _diagram->how.text,
                                                          600);

        node->words = d_rect2d_make(0.0,
                                    0.0,
                                    0.0,
                                    0.0);

        if ( (node->half.x <= 0.0) &&
             (node->half.y <= 0.0) )
        {
            node->half.x =
                (_diagram->how.dots) ? radius : ((width / 2.0) + PILL_SIDE);
            node->half.y = (_diagram->how.dots) ? radius : (PILL_HEIGHT / 2.0);
        }
    }

    return;
}

/**
 * @brief Says where the nodes go that nobody has placed.
 *
 * @param[in,out] _diagram  the diagram, its nodes measured.
 * @return true, or false without memory.
 */
static
bool
d_internal_diagram2d_place(
    struct dj_diagram2d* _diagram
)
{
    const size_t                 node_count = _diagram->node_count;
    const size_t                 link_count = _diagram->link_count;
    struct dj_graph_layout_node* nodes      =
        (struct dj_graph_layout_node*)calloc(
                                          node_count + 1u,
                                          sizeof(struct dj_graph_layout_node));
    struct dj_graph_layout_link* links      =
        (struct dj_graph_layout_link*)calloc(
                                          link_count + 1u,
                                          sizeof(struct dj_graph_layout_link));
    bool                         whole      = ( (nodes != NULL) &&
                                                (links != NULL) );

    for (size_t at = 0u; ( (whole) &&
                           (at < node_count) ); ++at)
    {
        nodes[at].width  = _diagram->nodes[at].half.x * 2.0;
        nodes[at].height = _diagram->nodes[at].half.y * 2.0;
    }

    for (size_t at = 0u; ( (whole) &&
                           (at < link_count) ); ++at)
    {
        links[at].from = _diagram->links[at].from;
        links[at].to   = _diagram->links[at].to;
    }

    d_diagram2d_release(_diagram);
    whole =
        ( (whole) &&
          (d_container_code(
               d_graph_layout_new(nodes,
                                  node_count,
                                  links,
                                  link_count,
                                  &_diagram->how.layout,
                                  &_diagram->layout)) ==
           D_CONTAINER_STATUS_OK) );

    for (size_t at = 0u; ( (whole) &&
                           (at < node_count) ); ++at)
    {
        const struct dj_graph_layout_point middle = d_graph_layout_position(
                                                        _diagram->layout,
                                                        at);
        struct dj_diagram2d_node*          node   = &_diagram->nodes[at];

        node->at.x = (node->placed) ? node->at.x : middle.x;
        node->at.y = (node->placed) ? node->at.y : middle.y;
    }

    free(nodes);
    free(links);

    return whole;
}

/**
 * @brief Whether a link runs the way the picture does, far enough to be drawn
 *        so.
 *
 * @param[in] _diagram  the diagram.
 * @param[in] _link     the link's number.
 * @return true if so; one that does not is a line between two nodes.
 */
static
bool
d_internal_diagram2d_goes_on(
    const struct dj_diagram2d* _diagram,
    uint32_t                   _link
)
{
    const struct dj_diagram2d_link* link   = &_diagram->links[_link];
    const struct dj_point2d         from   = _diagram->nodes[link->from].at;
    const struct dj_point2d         to     = _diagram->nodes[link->to].at;
    const double                    across =
        ((to.x - from.x) * _diagram->way.x) -
        _diagram->nodes[link->from].half.x - _diagram->nodes[link->to].half.x;
    const double                    down   =
        ((to.y - from.y) * _diagram->way.y) -
        _diagram->nodes[link->from].half.y - _diagram->nodes[link->to].half.y;

    return ( (_diagram->flows) &&
             (((_diagram->way.x != 0.0) ? across : down) > 8.0) );
}

// dj_internal_diagram2d_stand
//   struct: a node beside a link's straight line: how far to its left, how much
// room it has, and how far the link is aside there for each unit it is so at
// its middle.
struct dj_internal_diagram2d_stand
{
    double aside;
    double room;
    double share;
};

/**
 * @brief How a node stands beside the straight line from one node of a link to
 *        the other.
 *
 * @param[in]  _diagram  the diagram.
 * @param[in]  _link     the link's number.
 * @param[in]  _node     the node's number.
 * @param[in]  _apart    the paper between a line and a node.
 * @param[in]  _most     how far aside the line may be.
 * @param[out] _out      receives how.
 * @return true; false for one of its own nodes, for one before it or after it,
 *         and for one that a line no further aside does not reach.
 */
static
bool
d_internal_diagram2d_stands(
    const struct dj_diagram2d*          _diagram,
    uint32_t                            _link,
    uint32_t                            _node,
    double                              _apart,
    double                              _most,
    struct dj_internal_diagram2d_stand* _out
)
{
    const struct dj_diagram2d_link* link = &_diagram->links[_link];
    const struct dj_point2d         half = _diagram->nodes[_node].half;
    const double                    dx   =
        _diagram->nodes[_node].at.x - _diagram->nodes[link->from].at.x;
    const double                    dy   =
        _diagram->nodes[_node].at.y - _diagram->nodes[link->from].at.y;

    _out->aside = (dx * link->way.y) - (dy * link->way.x);
    _out->room  =
        ((_diagram->how.dots)
         ? half.x
         : ((half.x * fabs(link->way.y)) + (half.y * fabs(link->way.x)))) +
        _apart;

    // most nodes are nowhere near most lines
    if (fabs(_out->aside) >= (_out->room + _most))
    {
        return false;
    }

    const double along =
        ((dx * link->way.x) + (dy * link->way.y)) / link->length;

    _out->share = 4.0 * along * (1.0 - along);

    return ( (_node != link->from)  &&
             (_node != link->to)    &&
             (along > 0.0)          &&
             (along < 1.0) );
}

/**
 * @brief How many nodes a link runs over.
 *
 * @param[in] _diagram  the diagram.
 * @param[in] _link     the link's number.
 * @param[in] _apart    the paper between a line and a node.
 * @param[in] _bow      how far aside its middle is.
 * @return how many, but for its own.
 */
static
uint32_t
d_internal_diagram2d_runs_over(
    const struct dj_diagram2d* _diagram,
    uint32_t                   _link,
    double                     _apart,
    double                     _bow
)
{
    struct dj_internal_diagram2d_stand stand = { 0.0, 0.0, 0.0 };
    const double                       most  = fabs(_bow);
    uint32_t                           over  = 0u;

    for (uint32_t at = 0u; at < _diagram->node_count; ++at)
    {
        over +=
            ( (d_internal_diagram2d_stands(_diagram,
                                           _link,
                                           at,
                                           _apart,
                                           most,
                                           &stand)) &&
              (fabs((_bow * stand.share) - stand.aside) < stand.room) )
            ? 1u
            : 0u;
    }

    return over;
}

/**
 * @brief How far aside a link bows to go round the nodes on its way, where it
 *        can.
 *
 * @param[in] _diagram  the diagram.
 * @param[in] _link     the link's number.
 * @param[in] _apart    the paper between a line and a node.
 * @param[in] _bow      how far aside its middle would be.
 * @return the distance, to the left of the way it goes; what it was where no
 *         other runs over fewer.
 */
static
double
d_internal_diagram2d_round(
    const struct dj_diagram2d* _diagram,
    uint32_t                   _link,
    double                     _apart,
    double                     _bow
)
{
    const double                       most   =
        BOW_MOST * _diagram->links[_link].length;
    struct dj_internal_diagram2d_stand stand  = { 0.0, 0.0, 0.0 };
    uint32_t                           fewest = d_internal_diagram2d_runs_over(
                                                    _diagram,
                                                    _link,
                                                    _apart,
                                                    _bow);
    double                             best   = _bow;
    double                             left   = 0.0;
    double                             right  = 0.0;

    if ( (fewest == 0u) ||
         (fewest > CROWD) )
    {
        return _bow;
    }

    for (uint32_t at = 0u; at < _diagram->node_count; ++at)
    {
        if (d_internal_diagram2d_stands(_diagram,
                                        _link,
                                        at,
                                        _apart,
                                        0.0,
                                        &stand))
        {
            // a hair more, so that what is passed is not still touched
            left  = fmax(left,
                         ((stand.aside + stand.room) / stand.share) + 0.5);
            right = fmax(right,
                         ((stand.room - stand.aside) / stand.share) + 0.5);
        }
    }

    const double tried[2] =
        { (left <= right) ? left : -right, (left <= right) ? -right : left };

    for (size_t at = 0u; at < D_ARRAY_COUNT(tried); ++at)
    {
        const bool     near = (fabs(tried[at]) <= most);
        const uint32_t over =
            (near) ? d_internal_diagram2d_runs_over(_diagram,
                                                    _link,
                                                    _apart,
                                                    tried[at]) : fewest;

        best   = (over < fewest) ? tried[at] : best;
        fewest = (over < fewest) ? over : fewest;
    }

    return best;
}

/**
 * @brief How far aside a link bows, so that those between the same two nodes
 *        are not one line, and one alone goes round what stands on it.
 *
 * @param[in] _diagram  the diagram.
 * @param[in] _link     the link's number.
 * @param[in] _apart    the paper between a line and a node.
 * @return the distance, to the left of the way it goes.
 */
static
double
d_internal_diagram2d_bow(
    const struct dj_diagram2d* _diagram,
    uint32_t                   _link,
    double                     _apart
)
{
    const struct dj_diagram2d_link* link  = &_diagram->links[_link];
    uint32_t                        count = 0u;
    uint32_t                        mine  = 0u;

    for (uint32_t at = 0u; at < _diagram->link_count; ++at)
    {
        const struct dj_diagram2d_link* other = &_diagram->links[at];
        const bool                      same  = ( (other->from == link->from) &&
                                                  (other->to == link->to) );

        if ( (same) ||
             ( (other->from == link->to) &&
               (other->to == link->from) ) )
        {
            mine   = (at == _link) ? count : mine;
            count += 1u;
        }
    }

    // those that go the other way see the same side as their left
    const double side = (link->from < link->to) ? 1.0 : -1.0;

    if (count > 1u)
    {
        return ((double)mine - ((double)(count - 1u) / 2.0)) * 26.0 * side;
    }

    return d_internal_diagram2d_round(
        _diagram,
        _link,
        _apart,
        ( (_diagram->flows) ||
          (_diagram->how.lines == D_DIAGRAM2D_LINES_CURVED) )
                                      ? (18.0 * side)
                                      : 0.0);
}

/**
 * @brief Says which way every link goes, and how far aside, once the nodes are
 *        placed.
 *
 * @param[in,out] _diagram  the diagram.
 */
static
void
d_internal_diagram2d_plan(
    struct dj_diagram2d* _diagram
)
{
    for (uint32_t at = 0u; at < _diagram->link_count; ++at)
    {
        struct dj_diagram2d_link*       link   = &_diagram->links[at];
        const struct dj_diagram2d_node* from   = &_diagram->nodes[link->from];
        const struct dj_diagram2d_node* to     = &_diagram->nodes[link->to];
        const bool                      same   = (link->from == link->to);
        const double                    dx     = to->at.x - from->at.x;
        const double                    dy     =
            (same) ? (-to->half.y - LOOP) : (to->at.y - from->at.y);
        const double                    length = fmax(hypot(dx,
                                                            dy),
                                                      1e-6);

        link->way.x  = dx / length;
        link->way.y  = dy / length;
        link->length = length;
    }

    for (uint32_t at = 0u; at < _diagram->link_count; ++at)
    {
        struct dj_diagram2d_link* link = &_diagram->links[at];
        const bool                bows = ( (link->from != link->to) &&
                                           (!d_internal_diagram2d_goes_on(
                                                 _diagram,
                                                 at)) );

        link->bow =
            (bows) ? d_internal_diagram2d_bow(_diagram,
                                              at,
                                              d_diagram2d_internal_apart(
                                                  _diagram,
                                                  link->stroke.width)) : 0.0;
    }

    return;
}

/**
 * @brief The box all of it is in.
 *
 * @param[in] _diagram  the diagram.
 * @param[in] _lines    the box the links and their words are in.
 * @return the box; one that holds nothing for a diagram of nothing.
 */
static
struct dj_rect2d
d_internal_diagram2d_extent(
    const struct dj_diagram2d* _diagram,
    struct dj_rect2d           _lines
)
{
    struct dj_rect2d all = _lines;

    for (uint32_t at = 0u; at < _diagram->node_count; ++at)
    {
        const struct dj_diagram2d_node* node = &_diagram->nodes[at];

        all = d_rect2d_add(all,
                           node->at.x - node->half.x,
                           node->at.y - node->half.y);
        all = d_rect2d_add(all,
                           node->at.x + node->half.x,
                           node->at.y + node->half.y);

        if (node->words.x0 < node->words.x1)
        {
            all = d_rect2d_join(all,
                                node->words);
        }
    }

    return all;
}

/*
d_diagram2d_lay
  The nodes, the links, the dots' words, and then the links'.
*/
bool
d_diagram2d_lay(
    struct dj_diagram2d* _diagram
)
{
    static const struct dj_point2d  WAYS[D_GRAPH_LAYOUT_DIRECTION_COUNT] =
        { { 1.0, 0.0 }, { 0.0, 1.0 }, { -1.0, 0.0 }, { 0.0, -1.0 } };
    const enum dj_graph_layout_kind kind                                 =
        _diagram->how.layout.kind;

    _diagram->flows = ( (kind == D_GRAPH_LAYOUT_LAYERED) ||
                        (kind == D_GRAPH_LAYOUT_TREE) );
    _diagram->way   = WAYS[_diagram->how.layout.direction];
    _diagram->box   = d_rect2d_none();
    d_internal_diagram2d_measure(_diagram);

    if (!d_internal_diagram2d_place(_diagram))
    {
        return false;
    }

    d_internal_diagram2d_plan(_diagram);

    if ( (_diagram->how.dots)                             &&
         (_diagram->how.words != D_DIAGRAM2D_WORDS_NONE)  &&
         (!d_diagram2d_internal_name(_diagram)) )
    {
        return false;
    }

    _diagram->box = d_internal_diagram2d_extent(
                        _diagram,
                        d_diagram2d_internal_trace(_diagram));

    return true;
}

/**
 * @brief How far it is from the middle of a node to its edge, on one side.
 *
 * @param[in] _diagram  the diagram.
 * @param[in] _node     the node's number.
 * @param[in] _to       the side, as a direction one long.
 * @return the distance.
 */
static
double
d_internal_diagram2d_reach(
    const struct dj_diagram2d* _diagram,
    uint32_t                   _node,
    struct dj_point2d          _to
)
{
    const struct dj_point2d half = _diagram->nodes[_node].half;

    if (_diagram->how.dots)
    {
        return half.x;
    }

    const double across = (_to.x != 0.0) ? (half.x / fabs(_to.x)) : HUGE_VAL;
    const double down   = (_to.y != 0.0) ? (half.y / fabs(_to.y)) : HUGE_VAL;

    return fmin(across,
                down);
}

/**
 * @brief Draws a piece of a line that flows: from one place to the next.
 *
 * @param[in]     _diagram  the diagram.
 * @param[in,out] _path     the path, at where the piece begins.
 * @param[in]     _a        where that is.
 * @param[in]     _b        where it ends.
 * @param[in]     _least    the least its handles reach.
 */
static
void
d_internal_diagram2d_piece(
    const struct dj_diagram2d* _diagram,
    struct dj_path2d*          _path,
    struct dj_point2d          _a,
    struct dj_point2d          _b,
    double                     _least
)
{
    const struct dj_point2d way   = _diagram->way;
    const double            ahead =
        ((_b.x - _a.x) * way.x) + ((_b.y - _a.y) * way.y);

    if (_diagram->how.lines == D_DIAGRAM2D_LINES_STRAIGHT)
    {
        d_path2d_line_to(_path,
                         _b.x,
                         _b.y);
    }
    else if ( (_diagram->how.lines == D_DIAGRAM2D_LINES_STEPPED) &&
              (ahead > 12.0) )
    {
        d_path2d_add_elbow(_path,
                           _a,
                           _b,
                           (way.x != 0.0),
                           6.0);
    }
    else
    {
        d_path2d_add_flow(_path,
                          _a,
                          _b,
                          way,
                          0.5,
                          _least);
    }

    return;
}

/**
 * @brief Draws a link that flows, round the nodes of the layers it passes.
 *
 * @param[in]  _diagram  the diagram.
 * @param[in]  _link     the link's number.
 * @param[out] _wire     receives the line, begun.
 */
static
void
d_internal_diagram2d_flow(
    const struct dj_diagram2d* _diagram,
    uint32_t                   _link,
    struct dj_diagram2d_wire*  _wire
)
{
    const struct dj_diagram2d_link*     link  = &_diagram->links[_link];
    const struct dj_point2d             way   = _diagram->way;
    const struct dj_point2d             from  = _diagram->nodes[link->from].at;
    const struct dj_point2d             to    = _diagram->nodes[link->to].at;
    const bool                          still =
        ( (!_diagram->nodes[link->from].placed) &&
          (!_diagram->nodes[link->to].placed) );
    size_t                              count = 0u;
    const struct dj_graph_layout_point* bends = (still) ? d_graph_layout_route(
                                                              _diagram->layout,
                                                              _link,
                                                              &count) : NULL;

    _wire->a.x    = way.x * _diagram->nodes[link->from].half.x;
    _wire->a.y    = way.y * _diagram->nodes[link->from].half.y;
    _wire->b.x    = -way.x * (_diagram->nodes[link->to].half.x + _wire->apart);
    _wire->b.y    = -way.y * (_diagram->nodes[link->to].half.y + _wire->apart);
    _wire->routed = (count > 0u);

    struct dj_point2d       here = { from.x + _wire->a.x, from.y + _wire->a.y };
    const struct dj_point2d end  = { to.x + _wire->b.x, to.y + _wire->b.y };

    d_path2d_move_to(&_wire->path,
                     here.x,
                     here.y);

    for (size_t at = 0u; at < count; ++at)
    {
        const struct dj_point2d next = { bends[at].x, bends[at].y };

        d_internal_diagram2d_piece(_diagram,
                                   &_wire->path,
                                   here,
                                   next,
                                   0.0);
        here = next;
    }

    d_internal_diagram2d_piece(_diagram,
                               &_wire->path,
                               here,
                               end,
                               (count > 0u) ? 0.0 : D_DIAGRAM2D_LEAST);

    if (_diagram->how.arrows)
    {
        const struct dj_point2d last = { end.x - here.x, end.y - here.y };

        d_path2d_add_barbs(
            &_wire->path,
            end,
            (_diagram->how.lines == D_DIAGRAM2D_LINES_STRAIGHT) ? last : way,
            _wire->barbs,
            BARB);
    }

    return;
}

/**
 * @brief Draws a link from middle to middle, as far as the shapes let it.
 *
 * @param[in]  _diagram  the diagram.
 * @param[in]  _link     the link's number.
 * @param[out] _wire     receives the line, begun.
 */
static
void
d_internal_diagram2d_chord(
    const struct dj_diagram2d* _diagram,
    uint32_t                   _link,
    struct dj_diagram2d_wire*  _wire
)
{
    const struct dj_diagram2d_link* link  = &_diagram->links[_link];
    const struct dj_point2d         from  = _diagram->nodes[link->from].at;
    const struct dj_point2d         to    = _diagram->nodes[link->to].at;
    const double                    long_ = fmax(hypot(to.x - from.x,
                                                       to.y - from.y),
                                                 1e-6);
    const struct dj_point2d         way =
        { (to.x - from.x) / long_, (to.y - from.y) / long_ };
    const double                    bow   = _diagram->links[_link].bow;
    const struct dj_point2d         bend =
        { ((from.x + to.x) / 2.0) + (way.y * bow * 2.0),
          ((from.y + to.y) / 2.0) - (way.x * bow * 2.0) };
    const double                    leave = fmax(hypot(bend.x - from.x,
                                                       bend.y - from.y),
                                                 1e-6);
    const double                    reach = fmax(hypot(to.x - bend.x,
                                                       to.y - bend.y),
                                                 1e-6);
    const struct dj_point2d         out =
        { (bend.x - from.x) / leave, (bend.y - from.y) / leave };
    const struct dj_point2d         in =
        { (to.x - bend.x) / reach, (to.y - bend.y) / reach };

    _wire->bow      = bow;
    _wire->trims[0] = d_internal_diagram2d_reach(_diagram,
                                                 link->from,
                                                 out);
    _wire->trims[1] = d_internal_diagram2d_reach(_diagram,
                                                 link->to,
                                                 in) + _wire->apart;

    const struct dj_point2d start =
        { from.x + (out.x * _wire->trims[0]),
          from.y + (out.y * _wire->trims[0]) };
    const struct dj_point2d end =
        { to.x - (in.x * _wire->trims[1]), to.y - (in.y * _wire->trims[1]) };

    d_path2d_move_to(&_wire->path,
                     start.x,
                     start.y);

    if (bow == 0.0)
    {
        d_path2d_line_to(&_wire->path,
                         end.x,
                         end.y);
    }
    else
    {
        d_path2d_quad_to(&_wire->path,
                         bend.x,
                         bend.y,
                         end.x,
                         end.y);
    }

    if (_diagram->how.arrows)
    {
        d_path2d_add_barbs(&_wire->path,
                           end,
                           in,
                           _wire->barbs,
                           BARB);
    }

    return;
}

/**
 * @brief Draws a link from a node to itself, over its far corner.
 *
 * @param[in]  _diagram  the diagram.
 * @param[in]  _link     the link's number.
 * @param[out] _wire     receives the line, begun.
 */
static
void
d_internal_diagram2d_loop(
    const struct dj_diagram2d* _diagram,
    uint32_t                   _link,
    struct dj_diagram2d_wire*  _wire
)
{
    const uint32_t          node = _diagram->links[_link].from;
    const struct dj_point2d at   = _diagram->nodes[node].at;
    const double            side = fmin(_diagram->nodes[node].half.x,
                                        16.0) * 0.8;
    const double            x    =
        at.x + _diagram->nodes[node].half.x - ((_diagram->how.dots)
                                               ? _diagram->nodes[node].half.x
                                               : (side * 1.6));
    const double            top  =
        at.y - _diagram->nodes[node].half.y - _wire->apart;
    const double            lift = LOOP;

    d_path2d_move_to(&_wire->path,
                     x - (side * 0.7),
                     top + ((_diagram->how.dots) ? 2.0 : 0.0));
    d_path2d_cubic_to(&_wire->path,
                      x - (side * 2.0),
                      top - lift,
                      x + (side * 2.0),
                      top - lift,
                      x + (side * 0.7),
                      top + ((_diagram->how.dots) ? 2.0 : 0.0));
    _wire->routed = true;

    if (_diagram->how.arrows)
    {
        const struct dj_point2d end =
            { x + (side * 0.7), top + ((_diagram->how.dots) ? 2.0 : 0.0) };
        const struct dj_point2d way = { -0.42, 0.9 };

        d_path2d_add_barbs(&_wire->path,
                           end,
                           way,
                           _wire->barbs,
                           BARB);
    }

    return;
}

/*
d_diagram2d_wire
  Back to its own node, the way the diagram runs, or from middle to middle.
*/
void
d_diagram2d_wire(
    const struct dj_diagram2d* _diagram,
    uint32_t                   _link,
    struct dj_diagram2d_wire*  _wire
)
{
    const struct dj_diagram2d_link* link    = &_diagram->links[_link];
    const struct dj_point2d         nowhere = { 0.0, 0.0 };

    d_path2d_init(&_wire->path);
    _wire->apart    = d_diagram2d_internal_apart(_diagram,
                                                 link->stroke.width);
    _wire->barbs    = d_diagram2d_internal_barbs(_diagram,
                                                 link->stroke.width);
    _wire->a        = nowhere;
    _wire->b        = nowhere;
    _wire->trims[0] = 0.0;
    _wire->trims[1] = 0.0;
    _wire->bow      = 0.0;
    _wire->routed   = false;

    if (link->from == link->to)
    {
        d_internal_diagram2d_loop(_diagram,
                                  _link,
                                  _wire);
    }
    else if (d_internal_diagram2d_goes_on(_diagram,
                                          _link))
    {
        d_internal_diagram2d_flow(_diagram,
                                  _link,
                                  _wire);
    }
    else
    {
        d_internal_diagram2d_chord(_diagram,
                                   _link,
                                   _wire);
        _wire->routed = _diagram->flows;
    }

    return;
}
