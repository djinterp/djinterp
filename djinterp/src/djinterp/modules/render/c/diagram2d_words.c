/*******************************************************************************
* djinterp [render]                                            diagram2d_words.c
*
*   Words where nothing is under them (diagram2d_words.h).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/render/c/diagram2d_words.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "./diagram2d_words.h"  // corresponding header
// std
#include <math.h>    // HUGE_VAL, atan2, cos, fabs, fmax, hypot, round, sin
#include <stddef.h>  // NULL, size_t
#include <stdlib.h>  // calloc, free
#include <string.h>  // strlen
// djinterp
#include "../../../../../inc/djinterp/c/container/graph/graph_layout.h"  // d_graph_layout_extent
#include "../../../../../inc/djinterp/modules/render/c/diagram2d_draw.h"  // D_DIAGRAM2D_WORDS_SIZE
#include "../../../../../inc/djinterp/modules/render/c/path2d.h"  // d_path2d_point_at
#include "../../../../../inc/djinterp/modules/render/c/text2d.h"  // d_text2d_width
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t


//==============================================================================
// 1.  WORDS
//==============================================================================

// SIDES, LOOKS, QUARTER
//   constants: on how many sides of a dot its words are tried, at how many
// places a link is looked at, and a quarter turn.
#define SIDES   8u
#define LOOKS   25u
#define QUARTER 1.57079632679489661923

/**
 * @brief Whether two boxes lie over each other, or beside each other with too
 *        little between.
 *
 * @param[in] _a      one.
 * @param[in] _b      the other.
 * @param[in] _aside  how much is to be between them.
 * @return true if so; false where the second is empty.
 */
static
bool
d_internal_diagram2d_meet(
    struct dj_rect2d _a,
    struct dj_rect2d _b,
    double           _aside
)
{
    return ( (_b.x0 < _b.x1)             &&
             (_a.x0 < (_b.x1 + _aside))  &&
             (_a.x1 > (_b.x0 - _aside))  &&
             (_a.y0 < _b.y1)             &&
             (_a.y1 > _b.y0) );
}

/**
 * @brief The box a link's words are in.
 *
 * @param[in] _spot  where they are.
 * @return the box; an empty one where they are nowhere.
 */
static
struct dj_rect2d
d_internal_diagram2d_spot_box(
    const struct dj_diagram2d_spot* _spot
)
{
    const double x     = _spot->at.x + _spot->off.x;
    const double y     = _spot->at.y + _spot->off.y;
    const double share = (_spot->shown) ? 1.0 : 0.0;

    return d_rect2d_make(x - (_spot->half.x * share),
                         y - (_spot->half.y * share),
                         _spot->half.x * 2.0 * share,
                         _spot->half.y * 2.0 * share);
}

/**
 * @brief Whether words have a place that no node has, and no words before them.
 *
 * @param[in] _diagram  the diagram.
 * @param[in] _node     the number of the node they are about, which they may be
 *                      near; the count of nodes for a link's.
 * @param[in] _box      where they would go.
 * @return true if so.
 */
static
bool
d_internal_diagram2d_is_free(
    const struct dj_diagram2d* _diagram,
    uint32_t                   _node,
    struct dj_rect2d           _box
)
{
    for (uint32_t at = 0u; at < _diagram->node_count; ++at)
    {
        const struct dj_point2d middle = _diagram->nodes[at].at;
        const struct dj_point2d half   = _diagram->nodes[at].half;
        const struct dj_rect2d  body   = d_rect2d_make(middle.x - half.x,
                                                       middle.y - half.y,
                                                       half.x * 2.0,
                                                       half.y * 2.0);

        if ( ( (at != _node) &&
               (d_internal_diagram2d_meet(_box,
                                          body,
                                          0.0)) ) ||
             (d_internal_diagram2d_meet(_box,
                                        _diagram->nodes[at].words,
                                        3.0)) )
        {
            return false;
        }
    }

    // every dot has its words before the first link has
    for (uint32_t at = 0u; ( (_node == _diagram->node_count) &&
                             (at < _diagram->link_count) ); ++at)
    {
        if (d_internal_diagram2d_meet(
                _box,
                d_internal_diagram2d_spot_box(&_diagram->links[at].words),
                3.0))
        {
            return false;
        }
    }

    return true;
}

/**
 * @brief Where the words of a dot go on one side of it.
 *
 * @param[in] _diagram  the diagram.
 * @param[in] _node     the node's number.
 * @param[in] _angle    the side, as the angle at which it is from the middle of
 *                      the dot.
 * @return the box they take.
 */
static
struct dj_rect2d
d_internal_diagram2d_beside(
    const struct dj_diagram2d* _diagram,
    uint32_t                   _node,
    double                     _angle
)
{
    const char*             label  = _diagram->nodes[_node].label;
    const double            high   = _diagram->how.text;
    const double            width  = d_text2d_width(label,
                                                    strlen(label),
                                                    high,
                                                    400);
    const double            room   =
        _diagram->nodes[_node].half.x + _diagram->how.ring + 3.0;
    const double            across = cos(_angle);
    const double            down   = sin(_angle);
    const struct dj_point2d middle = _diagram->nodes[_node].at;

    if (fabs(across) < 0.35)
    {
        return d_rect2d_make(
            middle.x + (across * room) - (width / 2.0),
            middle.y + ((down > 0.0) ? (room - 1.0) : (1.0 - room - high)),
            width,
            high);
    }

    // as far out as keeps their nearest corner off the dot
    const double level  = room / fabs(across);
    const double corner = ((fabs(down) * high) + sqrt(fmax(
        0.0,
        (4.0 * room * room) - (across * across * high * high)))) / 2.0;
    const double out    =
        ((fabs(down) * level) <= (high / 2.0)) ? level : corner;

    return d_rect2d_make(
               middle.x + (across * out) - ((across > 0.0) ? 0.0 : width),
               middle.y + (down * out) - (high / 2.0),
               width,
               high);
}

/**
 * @brief How much of a link is under a box: of its line, where one that goes
 *        aside is four straight pieces, and of the arrow it ends at a node
 *        with.
 *
 * @param[in] _diagram  the diagram.
 * @param[in] _link     the link's number.
 * @param[in] _node     the node.
 * @param[in] _box      the box.
 * @return how long that is.
 */
static
double
d_internal_diagram2d_under(
    const struct dj_diagram2d* _diagram,
    uint32_t                   _link,
    uint32_t                   _node,
    struct dj_rect2d           _box
)
{
    const struct dj_diagram2d_link* link   = &_diagram->links[_link];
    const struct dj_point2d         a      = _diagram->nodes[link->from].at;
    const struct dj_point2d         b =
        { a.x + (link->way.x * link->length),
          a.y + (link->way.y * link->length) };
    const uint32_t                  pieces = (link->bow == 0.0) ? 1u : 4u;
    const struct dj_rect2d          wide   = d_rect2d_grow(
        _box,
        1.0 + (link->stroke.width / 2.0));
    struct dj_point2d               last   = a;
    struct dj_point2d               here   = a;
    double                          all    = 0.0;

    for (uint32_t at = 1u; at <= pieces; ++at)
    {
        const double            along = (double)at / (double)pieces;
        const double            aside = 4.0 * along * (1.0 - along) * link->bow;
        const struct dj_point2d next =
            { a.x + ((b.x - a.x) * along) + (link->way.y * aside),
              a.y + ((b.y - a.y) * along) - (link->way.x * aside) };

        all += d_rect2d_line_within(wide,
                                    here,
                                    next);
        last = here;
        here = next;
    }

    if (link->to == _node)
    {
        const double            barbs = d_diagram2d_internal_barbs(
                                            _diagram,
                                            link->stroke.width);
        const double            tip   =
            d_diagram2d_internal_apart(_diagram,
                                       link->stroke.width) +
            _diagram->nodes[_node].half.x;
        const double            reach = fmax(hypot(last.x - b.x,
                                                   last.y - b.y),
                                             1e-6);
        const struct dj_point2d back =
            { (last.x - b.x) / reach, (last.y - b.y) / reach };
        const struct dj_point2d from =
            { b.x + (back.x * tip), b.y + (back.y * tip) };
        const struct dj_point2d to =
            { from.x + (back.x * barbs), from.y + (back.y * barbs) };

        all += d_rect2d_line_within(d_rect2d_grow(_box,
                                                  1.0 + (barbs * 0.5)),
                                    from,
                                    to);
    }

    return all;
}

/**
 * @brief Says what each side of a dot costs its words: how much of the lines,
 *        and of the arrows that end at it, is under them there.
 *
 * @param[in]     _diagram  the diagram.
 * @param[in]     _node     the node's number.
 * @param[in]     _sides    the box they would take on each.
 * @param[in,out] _costs    the costs; one without end stays so.
 */
static
void
d_internal_diagram2d_weigh(
    const struct dj_diagram2d* _diagram,
    uint32_t                   _node,
    const struct dj_rect2d     _sides[SIDES],
    double                     _costs[SIDES]
)
{
    const struct dj_point2d middle = _diagram->nodes[_node].at;
    double                  reach  = 0.0;

    for (uint32_t side = 0u; side < SIDES; ++side)
    {
        reach = fmax(reach,
                     fmax(_sides[side].x1 - middle.x,
                          middle.x - _sides[side].x0));
        reach = fmax(reach,
                     fmax(_sides[side].y1 - middle.y,
                          middle.y - _sides[side].y0));
    }

    for (uint32_t at = 0u; at < _diagram->link_count; ++at)
    {
        const struct dj_diagram2d_link* link  = &_diagram->links[at];
        const double                    dx    =
            middle.x - _diagram->nodes[link->from].at.x;
        const double                    dy    =
            middle.y - _diagram->nodes[link->from].at.y;
        const double                    aside =
            fabs((dx * link->way.y) - (dy * link->way.x));
        const double                    along =
            (dx * link->way.x) + (dy * link->way.y);
        const double                    about =
            (reach * 1.5) + fabs(link->bow) + link->stroke.width +
            D_DIAGRAM2D_INTERNAL_BARBS;

        // most lines are nowhere near
        if ( (aside < about)   &&
             (along > -about)  &&
             (along < (link->length + about)) )
        {
            for (uint32_t side = 0u; side < SIDES; ++side)
            {
                _costs[side] +=
                    (_costs[side] < HUGE_VAL) ? d_internal_diagram2d_under(
                                                    _diagram,
                                                    at,
                                                    _node,
                                                    _sides[side]) : 0.0;
            }
        }
    }

    return;
}

/**
 * @brief Finds the side of a dot for its words: the one with the least of the
 *        lines under them that has room; out from the middle of a ring, or
 *        below, where all are the same.
 *
 * @param[in] _diagram  the diagram.
 * @param[in] _node     the node's number.
 * @return the box they take; an empty one where none has room and not all are
 *         wanted.
 */
static
struct dj_rect2d
d_internal_diagram2d_side(
    const struct dj_diagram2d* _diagram,
    uint32_t                   _node
)
{
    const struct dj_graph_layout_point all   =
        d_graph_layout_extent(_diagram->layout);
    const bool                         round =
        ( (_diagram->how.layout.kind == D_GRAPH_LAYOUT_CIRCLE) ||
          (_diagram->how.layout.kind == D_GRAPH_LAYOUT_RADIAL) );
    const double                       dx    =
        _diagram->nodes[_node].at.x - (all.x / 2.0);
    const double                       dy    =
        _diagram->nodes[_node].at.y - (all.y / 2.0);
    const double                       first =
        ( (round) &&
          (hypot(dx,
                 dy) > 1.0) ) ? atan2(dy,
                                      dx) : QUARTER;
    // filled before they are read
    struct dj_rect2d                   sides[SIDES];
    double                             costs[SIDES];
    bool                               open[SIDES];
    bool                               some  = false;
    uint32_t                           best  = 0u;

    for (uint32_t at = 0u; at < SIDES; ++at)
    {
        // the first, then ever further from it, to one side and to the other
        const double turn =
            (double)((at + 1u) / 2u) * (((at % 2u) == 1u) ? 0.5 : -0.5);

        sides[at] = d_internal_diagram2d_beside(_diagram,
                                                _node,
                                                first + (turn * QUARTER));
        costs[at] = fabs(turn) * 4.0;
        open[at]  = d_internal_diagram2d_is_free(_diagram,
                                                 _node,
                                                 sides[at]);
        some      = ( (some) ||
                      (open[at]) );
    }

    if ( (!some) &&
         (_diagram->how.words != D_DIAGRAM2D_WORDS_ALL) )
    {
        return d_rect2d_make(0.0,
                             0.0,
                             0.0,
                             0.0);
    }

    for (uint32_t at = 0u; at < SIDES; ++at)
    {
        costs[at] = ( (some) &&
                      (!open[at]) ) ? HUGE_VAL : costs[at];
    }

    d_internal_diagram2d_weigh(_diagram,
                               _node,
                               sides,
                               costs);

    for (uint32_t at = 1u; at < SIDES; ++at)
    {
        best = (costs[at] < costs[best]) ? at : best;
    }

    return sides[best];
}

/*
d_diagram2d_internal_name
  One after another, each where it costs least.
*/
bool
d_diagram2d_internal_name(
    struct dj_diagram2d* _diagram
)
{
    const uint32_t count   = _diagram->node_count;
    bool*          seen    = (bool*)calloc((size_t)count + 1u,
                                           sizeof(bool));
    uint32_t*      degrees = (uint32_t*)calloc((size_t)count + 1u,
                                               sizeof(uint32_t));
    const bool     whole   = ( (seen != NULL) &&
                               (degrees != NULL) );

    for (uint32_t at = 0u; ( (whole) &&
                             (at < _diagram->link_count) ); ++at)
    {
        degrees[_diagram->links[at].from] += 1u;
        degrees[_diagram->links[at].to]   += 1u;
    }

    for (uint32_t step = 0u; ( (whole) &&
                               (step < count) ); ++step)
    {
        uint32_t best = count;

        for (uint32_t at = 0u; at < count; ++at)
        {
            const uint32_t most   = (best < count) ? best : at;
            const double   more   =
                _diagram->nodes[at].weight - _diagram->nodes[most].weight;
            const bool     before = ( (more > 0.0) ||
                                      ( (more == 0.0) &&
                                        (degrees[at] > degrees[most]) ) );

            best = ( (!seen[at]) &&
                     ( (best == count) ||
                       (before) ) ) ? at : best;
        }

        seen[best]                  = true;
        _diagram->nodes[best].words = d_internal_diagram2d_side(_diagram,
                                                                best);
    }

    free(degrees);
    free(seen);

    return whole;
}

/**
 * @brief Moves a link's words off it: over it, or to its right where it runs up
 *        or down; or to the other side.
 *
 * @param[in]     _diagram  the diagram.
 * @param[in]     _places   the places the link was looked at.
 * @param[in]     _reach    how many of them on each side of the middle one are
 *                          as near as the words are long.
 * @param[in]     _apart    the paper between the line and them.
 * @param[in,out] _spot     where they are.
 * @return true, or false where a node or other words are in the way on both.
 */
static
bool
d_internal_diagram2d_aside(
    const struct dj_diagram2d* _diagram,
    const struct dj_point2d    _places[LOOKS],
    uint32_t                   _reach,
    double                     _apart,
    struct dj_diagram2d_spot*  _spot
)
{
    const struct dj_point2d middle = _places[LOOKS / 2u];
    const uint32_t          first  = (LOOKS / 2u) - _reach;
    const uint32_t          last   = (LOOKS / 2u) + _reach;
    const double            dx     = _places[last].x - _places[first].x;
    const double            dy     = _places[last].y - _places[first].y;
    const double            long_  = fmax(hypot(dx,
                                                dy),
                                          1e-6);
    const bool              level  = (fabs(dx) > (long_ * 0.25));
    const double            sign   = ( ( (level) &&
                                         (dx < 0.0) ) ||
                                       ( (!level) &&
                                         (dy < 0.0) ) ) ? -1.0 : 1.0;
    struct dj_point2d       side =
        { (sign * dy) / long_, (-sign * dx) / long_ };

    for (uint32_t turn = 0u; turn < 2u; ++turn)
    {
        // clear of the line all along them, not at its middle alone
        double out = 0.0;

        for (uint32_t at = first; at <= last; ++at)
        {
            out = fmax(
                out,
                ((_places[at].x - middle.x) * side.x) +
                       ((_places[at].y - middle.y) * side.y));
        }

        out         +=
            (fabs(side.x) * _spot->half.x) + (fabs(side.y) * _spot->half.y) +
            _apart + 1.0;
        _spot->off.x = side.x * out;
        _spot->off.y = side.y * out;

        if (d_internal_diagram2d_is_free(_diagram,
                                         _diagram->node_count,
                                         d_internal_diagram2d_spot_box(_spot)))
        {
            return true;
        }

        side.x = -side.x;
        side.y = -side.y;
    }

    return false;
}

/**
 * @brief Finds where a link's words go: on it, where enough of it is seen
 *        before them and after them, or beside it.
 *
 * @param[in] _diagram  the diagram.
 * @param[in] _link     the link's number.
 * @param[in] _wire     the link as it is drawn.
 * @return where.
 */
static
struct dj_diagram2d_spot
d_internal_diagram2d_spot(
    const struct dj_diagram2d*      _diagram,
    uint32_t                        _link,
    const struct dj_diagram2d_wire* _wire
)
{
    const char*              label  = _diagram->links[_link].label;
    const double             size   =
        _diagram->how.text * D_DIAGRAM2D_WORDS_SIZE;
    const double             length =
        d_path2d_length(&_wire->path,
                        0.5) - (_wire->barbs * 2.0);
    struct dj_diagram2d_spot spot =
        { { 0.0, 0.0 }, { 0.0, 0.0 },
          { d_text2d_width(label, strlen(label), size, 400) / 2.0, size * 0.5 },
          ( (label[0] != 0) &&
            (_diagram->how.words != D_DIAGRAM2D_WORDS_NONE) ),
          false };
    struct dj_point2d        places[LOOKS];  // filled before they are read
    uint32_t                 under  = 0u;
    uint32_t                 beside = 0u;

    for (uint32_t at = 0u; ( (spot.shown) &&
                             (at < LOOKS) ); ++at)
    {
        spot.shown = d_path2d_point_at(
                         &_wire->path,
                         (length * (double)at) / (double)(LOOKS - 1u),
                         0.5,
                         &places[at],
                         NULL);
    }

    if (!spot.shown)
    {
        return spot;
    }

    spot.at = places[LOOKS / 2u];

    for (uint32_t at = 0u; at < LOOKS; ++at)
    {
        const double dx = fabs(places[at].x - spot.at.x);
        const double dy = fabs(places[at].y - spot.at.y);

        under  += ( (dx < (spot.half.x + 4.0)) &&
                    (dy < (size * 0.75)) ) ? 1u : 0u;
        beside += (fmax(dx,
                        dy) < (spot.half.x + 2.0)) ? 1u : 0u;
    }

    spot.over =
        ((length * (1.0 - ((double)under / (double)LOOKS))) >=
         ((_wire->barbs + 5.0) * 2.0));

    if ( (spot.over) &&
         (d_internal_diagram2d_is_free(_diagram,
                                       _diagram->node_count,
                                       d_internal_diagram2d_spot_box(&spot))) )
    {
        return spot;
    }

    spot.over = !d_internal_diagram2d_aside(_diagram,
                                            places,
                                            (beside < 3u) ? 1u : (beside / 2u),
                                            _wire->apart,
                                            &spot);

    // where all are wanted, on it; else a reader is told by its tip
    if (spot.over)
    {
        spot.off.x = 0.0;
        spot.off.y = 0.0;
        spot.shown = (_diagram->how.words == D_DIAGRAM2D_WORDS_ALL);
    }

    return spot;
}

/*
d_diagram2d_internal_trace
  Each as it will be drawn, and let go of again.
*/
struct dj_rect2d
d_diagram2d_internal_trace(
    struct dj_diagram2d* _diagram
)
{
    struct dj_rect2d all = d_rect2d_none();

    // those that are looked at later are in nobody's way
    for (uint32_t at = 0u; at < _diagram->link_count; ++at)
    {
        _diagram->links[at].words.shown = false;
    }

    for (uint32_t at = 0u; at < _diagram->link_count; ++at)
    {
        struct dj_diagram2d_spot* words = &_diagram->links[at].words;
        struct dj_diagram2d_wire  wire;  // filled before it is read

        d_diagram2d_wire(_diagram,
                         at,
                         &wire);
        *words = d_internal_diagram2d_spot(_diagram,
                                           at,
                                           &wire);
        all    = d_rect2d_join(all,
                               d_path2d_bounds(&wire.path));
        d_path2d_release(&wire.path);

        if (words->shown)
        {
            all = d_rect2d_join(all,
                                d_internal_diagram2d_spot_box(words));
        }
    }

    return all;
}
