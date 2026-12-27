/*******************************************************************************
* djinterp [render]                                      scene2d_tests_diagram.c
*
* The scenes' suite, block "diagram": things and the lines between them, laid
* out (diagram2d.h) and drawn (diagram2d_draw.h).
*
*
* requires:  C17
* path:      /tests/djinterp/modules/render/c/scene2d_tests_diagram.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "./scene2d_tests.h"  // corresponding header

// std
#include <math.h>     // cos, sin
#include <stdbool.h>  // bool
#include <stddef.h>   // NULL
// tested
#include "../../../../../inc/djinterp/c/container/graph/graph_layout_options.h"  // D_GRAPH_LAYOUT_*
#include "../../../../../inc/djinterp/modules/render/c/diagram2d.h"  // d_diagram2d_*
#include "../../../../../inc/djinterp/modules/render/c/diagram2d_draw.h"  // d_diagram2d_draw_*
#include "../../../../../inc/djinterp/modules/render/c/diagram2d_options.h"  // d_diagram2d_options_*
#include "../../../../../inc/djinterp/modules/render/c/look2d.h"  // dj_look2d
#include "../../../../../inc/djinterp/modules/render/c/palette2d.h"  // d_palette2d_of_paper
#include "../../../../../inc/djinterp/modules/render/c/path2d.h"  // d_path2d_*
#include "../../../../../inc/djinterp/modules/render/c/scene2d.h"  // d_scene2d_*
#include "../../../../../inc/djinterp/modules/render/c/text2d.h"  // d_text2d_width


// PARTS, LINKS
//   constants: how many things the first diagram has, and how many lines.
#define PARTS 6u
#define LINKS 7u

/**
 * @brief The next of a run of numbers, the same on every machine.
 *
 * @param[in,out] _state  the run's state.
 * @param[in]     _below  what the number is below.
 * @return the number.
 */
static
uint32_t
d_internal_tests_scene2d_next(
    uint32_t* _state,
    uint32_t  _below
)
{
    *_state = (*_state * 1664525u) + 1013904223u;

    return (*_state >> 16) % _below;
}

/**
 * @brief A look on white paper.
 *
 * @return it.
 */
static
struct dj_look2d
d_internal_tests_scene2d_look()
{
    const struct dj_palette2d palette =
        d_palette2d_of_paper(d_color_rgba_u8_from_rgb_hex(0xFFFFFFu));

    return d_look2d_of(&palette);
}

/**
 * @brief A line for a link.
 *
 * @param[in] _width  how wide it is.
 * @return it.
 */
static
struct dj_scene2d_stroke
d_internal_tests_scene2d_line(
    double _width
)
{
    return d_scene2d_stroke_round(d_tests_scene2d_paint(0x707070u),
                                  _width);
}

/**
 * @brief Whether two boxes lie over each other.
 *
 * @param[in] _a  one.
 * @param[in] _b  the other.
 * @return true if so.
 */
static
bool
d_internal_tests_scene2d_meet(
    struct dj_rect2d _a,
    struct dj_rect2d _b
)
{
    return ( (_a.x0 < _b.x1)  &&
             (_b.x0 < _a.x1)  &&
             (_a.y0 < _b.y1)  &&
             (_b.y0 < _a.y1) );
}

/**
 * @brief The box a node is in.
 *
 * @param[in] _node  the node, laid out.
 * @return it.
 */
static
struct dj_rect2d
d_internal_tests_scene2d_node_box(
    const struct dj_diagram2d_node* _node
)
{
    return d_rect2d_make(_node->at.x - _node->half.x,
                         _node->at.y - _node->half.y,
                         _node->half.x * 2.0,
                         _node->half.y * 2.0);
}

/**
 * @brief The box a link's words are in.
 *
 * @param[in] _spot  where they are.
 * @return it.
 */
static
struct dj_rect2d
d_internal_tests_scene2d_words_box(
    const struct dj_diagram2d_spot* _spot
)
{
    return d_rect2d_make(_spot->at.x + _spot->off.x - _spot->half.x,
                         _spot->at.y + _spot->off.y - _spot->half.y,
                         _spot->half.x * 2.0,
                         _spot->half.y * 2.0);
}

/**
 * @brief Whether one box is in another.
 *
 * @param[in] _of  the one.
 * @param[in] _in  the other.
 * @return true if so.
 */
static
bool
d_internal_tests_scene2d_is_in(
    struct dj_rect2d _of,
    struct dj_rect2d _in
)
{
    return ( (_of.x0 >= (_in.x0 - 1e-6))  &&
             (_of.y0 >= (_in.y0 - 1e-6))  &&
             (_of.x1 <= (_in.x1 + 1e-6))  &&
             (_of.y1 <= (_in.y1 + 1e-6)) );
}

/**
 * @brief Six things and seven lines between them: a cycle, two lines between
 *        the same two, one of a thing to itself, and a thing nothing is tied
 *        to.
 *
 * @param[out] _nodes  the things.
 * @param[out] _links  the lines.
 */
static
void
d_internal_tests_scene2d_car(
    struct dj_diagram2d_node _nodes[PARTS],
    struct dj_diagram2d_link _links[LINKS]
)
{
    static const char* const NAMES[PARTS] =
        { "engine", "gearbox", "wheels", "battery", "lamp", "spare" };
    static const double      WEIGHTS[PARTS] = { 9.0, 4.0, 0.0, 0.0, 0.0, 0.0 };
    static const uint32_t    ENDS[LINKS][2] =
        { { 0u, 1u }, { 1u, 2u }, { 3u, 0u }, { 3u, 4u }, { 0u, 3u },
          { 0u, 0u }, { 0u, 1u } };

    for (uint32_t at = 0u; at < PARTS; ++at)
    {
        const struct dj_scene2d_paint own =
            ((at % 2u) == 0u)
            ? d_tests_scene2d_paint(0x2060C0u)
            : d_scene2d_paint_none();

        _nodes[at]        = d_diagram2d_node_of(NAMES[at],
                                                own);
        _nodes[at].weight = WEIGHTS[at];
        _nodes[at].ref    = 10u + at;
    }

    for (uint32_t at = 0u; at < LINKS; ++at)
    {
        _links[at]     = d_diagram2d_link_of(
            ENDS[at][0],
            ENDS[at][1],
            d_internal_tests_scene2d_line(1.5 + (0.5 * (double)at)));
        _links[at].ref = 20u + at;
    }

    _links[1].label = "torque";

    return;
}

/**
 * @brief Whether a line is drawn in a box, half a unit at a time.
 *
 * @param[in] _path  the line.
 * @param[in] _box   the box.
 * @return true if so.
 */
static
bool
d_internal_tests_scene2d_runs_in(
    const struct dj_path2d* _path,
    struct dj_rect2d        _box
)
{
    const double all = d_path2d_length(_path,
                                       0.25);
    bool         in  = false;

    for (double at = 0.0; at <= all; at += 0.5)
    {
        struct dj_point2d here = { 0.0, 0.0 };

        (void)d_path2d_point_at(_path,
                                at,
                                0.25,
                                &here,
                                NULL);
        in = ( (in) ||
               ( (here.x > _box.x0)  &&
                 (here.x < _box.x1)  &&
                 (here.y > _box.y0)  &&
                 (here.y < _box.y1) ) );
    }

    return in;
}

/**
 * @brief Whether a line keeps out of a thing, but for its edge.
 *
 * @param[in] _path  the line.
 * @param[in] _node  the thing, laid out.
 * @param[in] _dot   whether it is one, and not a box.
 * @return true if so.
 */
static
bool
d_internal_tests_scene2d_is_out(
    const struct dj_path2d*         _path,
    const struct dj_diagram2d_node* _node,
    bool                            _dot
)
{
    struct dj_rect2d box = d_internal_tests_scene2d_node_box(_node);

    if (_dot)
    {
        return (d_path2d_distance(_path,
                                  _node->at.x,
                                  _node->at.y,
                                  0.1) >= (_node->half.x - 0.1));
    }

    box.x0 += 0.1;
    box.y0 += 0.1;
    box.x1 -= 0.1;
    box.y1 -= 0.1;

    return !d_internal_tests_scene2d_runs_in(_path,
                                             box);
}

/**
 * @brief Whether a diagram that is laid out is as it says: no two of its things
 *        lie over each other, each line keeps out of both of its own, and all
 *        of it is in the diagram's box.
 *
 * @param[in] _diagram  the diagram.
 * @return true if so.
 */
static
bool
d_internal_tests_scene2d_stands(
    const struct dj_diagram2d* _diagram
)
{
    bool holds = true;

    for (uint32_t at = 0u; at < _diagram->node_count; ++at)
    {
        const struct dj_rect2d box =
            d_internal_tests_scene2d_node_box(&_diagram->nodes[at]);

        holds = ( (holds) &&
                  (d_internal_tests_scene2d_is_in(box,
                                                  _diagram->box)) );

        for (uint32_t before = 0u; before < at; ++before)
        {
            const struct dj_rect2d other =
                d_internal_tests_scene2d_node_box(&_diagram->nodes[before]);

            holds = ( (holds) &&
                      (!d_internal_tests_scene2d_meet(box,
                                                      other)) );
        }
    }

    for (uint32_t at = 0u; at < _diagram->link_count; ++at)
    {
        const struct dj_diagram2d_node* from =
            &_diagram->nodes[_diagram->links[at].from];
        const struct dj_diagram2d_node* to   =
            &_diagram->nodes[_diagram->links[at].to];
        const bool                      dots = _diagram->how.dots;
        struct dj_diagram2d_wire        wire;  // filled before it is read

        d_diagram2d_wire(_diagram,
                         at,
                         &wire);
        holds = ( (holds)                                  &&
                  (d_internal_tests_scene2d_is_out(&wire.path,
                                                   from,
                                                   dots))  &&
                  (d_internal_tests_scene2d_is_out(&wire.path,
                                                   to,
                                                   dots)) );
        holds = ( (holds) &&
                  (d_internal_tests_scene2d_is_in(d_path2d_bounds(&wire.path),
                                                  _diagram->box)) );
        d_path2d_release(&wire.path);
    }

    return holds;
}

/*
d_tests_scene2d_diagram_layouts
  - no two things lie over each other, whatever places them
  - a line keeps out of the thing it comes from and of the one it goes to, also
    one that comes back to its own
  - all of it, lines and words too, is in the box the diagram says it is in
*/
bool
d_tests_scene2d_diagram_layouts(void)
{
    const struct dj_diagram2d_options none = { 0 };

    for (uint32_t each = 0u; each < 36u; ++each)
    {
        struct dj_diagram2d_options how = none;
        struct dj_diagram2d_node    nodes[PARTS];
        struct dj_diagram2d_link    links[LINKS];
        struct dj_diagram2d         diagram;  // filled before it is read

        d_internal_tests_scene2d_car(nodes,
                                     links);
        d_diagram2d_options_init(&how);
        d_diagram2d_options_of_layout(&how,
                                      (enum dj_graph_layout_kind)(each % 6u),
                                      D_GRAPH_LAYOUT_RIGHT);
        how.lines = (enum dj_diagram2d_lines)((each / 6u) % 3u);
        how.dots  = (each >= 18u);
        d_diagram2d_init(&diagram,
                         nodes,
                         PARTS,
                         links,
                         LINKS,
                         &how);
        D_TEST_REQUIRE(d_diagram2d_lay(&diagram));
        D_TEST_EXPECT(d_internal_tests_scene2d_stands(&diagram));
        D_TEST_EXPECT(diagram.flows == ((each % 6u) < 2u));

        // laid out again, it is the same
        const struct dj_point2d last = nodes[PARTS - 1u].at;
        const struct dj_rect2d  box  = diagram.box;

        D_TEST_REQUIRE(d_diagram2d_lay(&diagram));
        D_TEST_EXPECT( (nodes[PARTS - 1u].at.x == last.x) &&
                       (nodes[PARTS - 1u].at.y == last.y) );
        D_TEST_EXPECT( (diagram.box.x0 == box.x0)  &&
                       (diagram.box.y0 == box.y0)  &&
                       (diagram.box.x1 == box.x1)  &&
                       (diagram.box.y1 == box.y1) );
        d_diagram2d_release(&diagram);
    }

    return true;
}

/*
d_tests_scene2d_diagram_ways
  - the thing a line goes to is farther along than the one it comes from, by the
    gap between layers at least
  - a line leaves its first by the side that looks that way and comes in by the
    other, and says where
*/
bool
d_tests_scene2d_diagram_ways(void)
{
    static const struct dj_point2d WAYS[4] =
        { { 1.0, 0.0 }, { 0.0, 1.0 }, { -1.0, 0.0 }, { 0.0, -1.0 } };

    for (uint32_t each = 0u; each < 8u; ++each)
    {
        const struct dj_point2d     way = WAYS[each % 4u];
        struct dj_diagram2d_options how;  // filled before it is read
        struct dj_diagram2d_node    nodes[PARTS];
        struct dj_diagram2d_link    links[LINKS];
        struct dj_diagram2d         diagram;
        struct dj_diagram2d_wire    wire;

        d_internal_tests_scene2d_car(nodes,
                                     links);
        d_diagram2d_options_init(&how);
        d_diagram2d_options_of_layout(
            &how,
            (each < 4u) ? D_GRAPH_LAYOUT_LAYERED : D_GRAPH_LAYOUT_TREE,
            (enum dj_graph_layout_direction)(each % 4u));
        d_diagram2d_init(&diagram,
                         nodes,
                         PARTS,
                         links,
                         LINKS,
                         &how);
        D_TEST_REQUIRE(d_diagram2d_lay(&diagram));
        D_TEST_EXPECT( (diagram.way.x == way.x) &&
                       (diagram.way.y == way.y) );

        const double ahead =
            ((nodes[2].at.x - nodes[1].at.x) * way.x) +
            ((nodes[2].at.y - nodes[1].at.y) * way.y);
        const double first = (way.x != 0.0) ? nodes[1].half.x : nodes[1].half.y;
        const double last  = (way.x != 0.0) ? nodes[2].half.x : nodes[2].half.y;

        D_TEST_EXPECT(ahead >= (first + last + how.layout.layer_gap - 1e-6));
        d_diagram2d_wire(&diagram,
                         1u,
                         &wire);
        D_TEST_EXPECT(((wire.a.x * way.x) + (wire.a.y * way.y)) >= first);
        D_TEST_EXPECT(((wire.b.x * way.x) + (wire.b.y * way.y)) <= -last);
        D_TEST_EXPECT( (!wire.routed)          &&
                       (wire.trims[0] == 0.0)  &&
                       (wire.barbs > 0.0) );
        d_path2d_release(&wire.path);
        d_diagram2d_release(&diagram);
    }

    return true;
}

/*
d_tests_scene2d_diagram_round
  - the line keeps clear of a thing that is on its way
  - one that is far leaves it straight
  - two lines between the same two things are not one
*/
bool
d_tests_scene2d_diagram_round(void)
{
    static const double ASIDE[4] = { 0.0, 4.0, -4.0, 90.0 };

    for (uint32_t each = 0u; each < 8u; ++each)
    {
        struct dj_diagram2d_options how;  // filled before it is read
        struct dj_diagram2d_node    nodes[3];
        struct dj_diagram2d_link    link = d_diagram2d_link_of(
            0u,
            2u,
            d_internal_tests_scene2d_line(1.5));
        struct dj_diagram2d         diagram;
        struct dj_diagram2d_wire    wire;

        for (uint32_t at = 0u; at < 3u; ++at)
        {
            nodes[at]        = d_diagram2d_node_of("b",
                                                   d_scene2d_paint_none());
            nodes[at].placed = true;
            nodes[at].at.x   = (at == 1u) ? 140.0 : (130.0 * (double)at);
            nodes[at].at.y   = (at == 1u) ? ASIDE[each % 4u] : 0.0;
        }

        d_diagram2d_options_init(&how);
        d_diagram2d_options_of_layout(&how,
                                      D_GRAPH_LAYOUT_SPRING,
                                      D_GRAPH_LAYOUT_RIGHT);
        how.dots = (each < 4u);
        d_diagram2d_init(&diagram,
                         nodes,
                         3u,
                         &link,
                         1u,
                         &how);
        D_TEST_REQUIRE(d_diagram2d_lay(&diagram));
        d_diagram2d_wire(&diagram,
                         0u,
                         &wire);
        D_TEST_EXPECT(d_path2d_distance(&wire.path,
                                        nodes[1].at.x,
                                        nodes[1].at.y,
                                        0.1) > (nodes[1].half.y + 1.0));
        D_TEST_EXPECT((wire.bow == 0.0) == (ASIDE[each % 4u] == 90.0));
        D_TEST_EXPECT( (wire.bow == link.bow)  &&
                       (link.length == 260.0)  &&
                       (link.way.x == 1.0) );
        D_TEST_EXPECT( (wire.trims[0] >= nodes[0].half.y) &&
                       (wire.trims[1] > nodes[2].half.y) );
        d_path2d_release(&wire.path);
        d_diagram2d_release(&diagram);
    }

    struct dj_diagram2d_options how;  // filled before it is read
    struct dj_diagram2d_node    nodes[PARTS];
    struct dj_diagram2d_link    links[LINKS];
    struct dj_diagram2d         diagram;

    d_internal_tests_scene2d_car(nodes,
                                 links);
    d_diagram2d_options_init(&how);
    d_diagram2d_options_of_layout(&how,
                                  D_GRAPH_LAYOUT_CIRCLE,
                                  D_GRAPH_LAYOUT_RIGHT);
    d_diagram2d_init(&diagram,
                     nodes,
                     PARTS,
                     links,
                     LINKS,
                     &how);
    D_TEST_REQUIRE(d_diagram2d_lay(&diagram));
    D_TEST_EXPECT(links[0].bow != links[6].bow);
    D_TEST_EXPECT(links[5].length > nodes[0].half.y);
    d_diagram2d_release(&diagram);

    return true;
}

/*
d_tests_scene2d_diagram_words
  - no words lie over a thing, or over words before them
  - where there is no room they are not there, but out of a grid that is rare
  - all of it is in the box
*/
bool
d_tests_scene2d_diagram_words(void)
{
    static const char* const NAMES[10] =
        { "Node 0", "Node 1", "Node 2", "Node 3", "Node 4", "Node 5", "Node 6",
          "Node 7", "Node 8", "Node 9" };
    uint32_t                 state     = 11u;
    uint32_t                 all       = 0u;
    uint32_t                 said      = 0u;

    for (uint32_t each = 0u; each < 240u; ++each)
    {
        const uint32_t              count = 3u + d_internal_tests_scene2d_next(
                                                     &state,
                                                     8u);
        struct dj_diagram2d_options how;  // filled before it is read
        struct dj_diagram2d_node    nodes[10];
        struct dj_diagram2d_link    links[10];
        struct dj_rect2d            taken[20];
        uint32_t                    boxes = 0u;
        bool                        clear = true;
        struct dj_diagram2d         diagram;

        for (uint32_t at = 0u; at < count; ++at)
        {
            const uint32_t from = d_internal_tests_scene2d_next(&state,
                                                                count);

            nodes[at]       = d_diagram2d_node_of(NAMES[at],
                                                  d_scene2d_paint_none());
            links[at]       = d_diagram2d_link_of(
                                  from,
                                  d_internal_tests_scene2d_next(&state,
                                                                count),
                                  d_internal_tests_scene2d_line(1.5));
            links[at].label = "goes";
        }

        d_diagram2d_options_init(&how);
        d_diagram2d_options_of_layout(&how,
                                      (enum dj_graph_layout_kind)(each % 6u),
                                      D_GRAPH_LAYOUT_RIGHT);
        how.dots = (((each / 6u) % 2u) != 0u);
        d_diagram2d_init(&diagram,
                         nodes,
                         count,
                         links,
                         count,
                         &how);
        D_TEST_REQUIRE(d_diagram2d_lay(&diagram));

        for (uint32_t at = 0u; at < count; ++at)
        {
            taken[boxes] = d_internal_tests_scene2d_node_box(&nodes[at]);
            boxes       += 1u;
        }

        for (uint32_t at = 0u; at < count; ++at)
        {
            const struct dj_rect2d box =
                d_internal_tests_scene2d_words_box(&links[at].words);

            // the things of a grid are close: there words have often no room
            all  += (how.layout.kind != D_GRAPH_LAYOUT_GRID) ? 1u : 0u;
            said += ( (how.layout.kind != D_GRAPH_LAYOUT_GRID) &&
                      (links[at].words.shown) ) ? 1u : 0u;

            if (links[at].words.shown)
            {
                for (uint32_t other = 0u; other < boxes; ++other)
                {
                    clear = ( (clear) &&
                              (!d_internal_tests_scene2d_meet(box,
                                                              taken[other])) );
                }

                clear        =
                    ( (clear) &&
                      (d_internal_tests_scene2d_is_in(box,
                                                      diagram.box)) );
                taken[boxes] = box;
                boxes       += 1u;
            }
        }

        D_TEST_EXPECT(clear);
        d_diagram2d_release(&diagram);
    }

    D_TEST_EXPECT((said * 10u) > (all * 8u));

    return true;
}

/*
d_tests_scene2d_diagram_dots
  - the words are where none of the dot's lines goes
  - the heaviest and the best tied have theirs first; those that have no room
    have none, unless all are wanted
*/
bool
d_tests_scene2d_diagram_dots(void)
{
    for (uint32_t each = 0u; each < 36u; ++each)
    {
        const double                turn =
            (double)each * 3.14159265358979 / 18.0;
        struct dj_diagram2d_options how;  // filled before it is read
        struct dj_diagram2d_node    nodes[4];
        struct dj_diagram2d_link    links[3];
        struct dj_diagram2d         diagram;

        nodes[0]        = d_diagram2d_node_of("Middle",
                                              d_scene2d_paint_none());
        nodes[0].placed = true;

        for (uint32_t at = 0u; at < 3u; ++at)
        {
            const double angle = turn + ((double)at * 3.14159265358979 / 2.0);

            nodes[at + 1u]        = d_diagram2d_node_of("a",
                                                        d_scene2d_paint_none());
            nodes[at + 1u].placed = true;
            nodes[at + 1u].at.x   = 160.0 * cos(angle);
            nodes[at + 1u].at.y   = 160.0 * sin(angle);
            links[at]             = d_diagram2d_link_of(
                                        (at == 0u) ? 0u : (at + 1u),
                                        (at == 0u) ? 1u : 0u,
                                        d_internal_tests_scene2d_line(1.5));
        }

        d_diagram2d_options_init(&how);
        d_diagram2d_options_of_layout(&how,
                                      D_GRAPH_LAYOUT_SPRING,
                                      D_GRAPH_LAYOUT_RIGHT);
        d_diagram2d_init(&diagram,
                         nodes,
                         4u,
                         links,
                         3u,
                         &how);
        D_TEST_REQUIRE(d_diagram2d_lay(&diagram));
        D_TEST_REQUIRE(nodes[0].words.x0 < nodes[0].words.x1);

        // what is seen of them stands on their line, and is as high as a
        // capital
        const double           high  = nodes[0].words.y1 - nodes[0].words.y0;
        const struct dj_rect2d words = d_rect2d_make(
            nodes[0].words.x0,
            nodes[0].words.y1 - (high * 0.86),
            nodes[0].words.x1 - nodes[0].words.x0,
            high * 0.72);

        for (uint32_t at = 0u; at < 3u; ++at)
        {
            struct dj_diagram2d_wire wire;  // filled before it is read

            d_diagram2d_wire(&diagram,
                             at,
                             &wire);
            D_TEST_EXPECT(!d_internal_tests_scene2d_runs_in(&wire.path,
                                                            words));
            d_path2d_release(&wire.path);
        }

        d_diagram2d_release(&diagram);
    }

    // twenty five dots with long names, close together
    struct dj_diagram2d_options how;  // filled before it is read
    struct dj_diagram2d_node    nodes[25];
    struct dj_diagram2d         diagram;
    uint32_t                    named[2] = { 0u, 0u };

    d_diagram2d_options_init(&how);
    d_diagram2d_options_of_layout(&how,
                                  D_GRAPH_LAYOUT_SPRING,
                                  D_GRAPH_LAYOUT_RIGHT);

    for (uint32_t each = 0u; each < 2u; ++each)
    {
        for (uint32_t at = 0u; at < 25u; ++at)
        {
            nodes[at]        = d_diagram2d_node_of("a rather long name",
                                                   d_scene2d_paint_none());
            nodes[at].placed = true;
            nodes[at].at.x   = 40.0 * (double)(at % 5u);
            nodes[at].at.y   = 40.0 * (double)(at / 5u);
            nodes[at].weight = (at == 12u) ? 5.0 : 1.0;
        }

        how.words =
            (each == 0u) ? D_DIAGRAM2D_WORDS_FITTING : D_DIAGRAM2D_WORDS_ALL;
        d_diagram2d_init(&diagram,
                         nodes,
                         25u,
                         NULL,
                         0u,
                         &how);
        D_TEST_REQUIRE(d_diagram2d_lay(&diagram));
        D_TEST_EXPECT(nodes[12].words.x0 < nodes[12].words.x1);

        for (uint32_t at = 0u; at < 25u; ++at)
        {
            named[each] += (nodes[at].words.x0 < nodes[at].words.x1) ? 1u : 0u;
        }

        d_diagram2d_release(&diagram);
    }

    D_TEST_EXPECT( (named[0] >= 1u)  &&
                   (named[0] < 25u)  &&
                   (named[1] == 25u) );

    return true;
}

/*
d_tests_scene2d_diagram_choices
  - the defaults are what the header says
  - a box is as wide as its label needs, and a dot as large as its weight among
    the others; a size that is given is kept
  - a thing that is put somewhere stays there, and the rest are laid out
  - without arrows a line has no barbs, and without words nothing has any
*/
bool
d_tests_scene2d_diagram_choices(void)
{
    struct dj_diagram2d_options how;  // filled before it is read
    struct dj_diagram2d_node    nodes[PARTS];
    struct dj_diagram2d_link    links[LINKS];
    struct dj_diagram2d         diagram;
    struct dj_diagram2d_wire    wire;

    d_diagram2d_options_init(&how);
    D_TEST_EXPECT( (how.layout.kind == D_GRAPH_LAYOUT_LAYERED)     &&
                   (how.layout.direction == D_GRAPH_LAYOUT_RIGHT)  &&
                   (how.lines == D_DIAGRAM2D_LINES_CURVED) );
    D_TEST_EXPECT( (how.words == D_DIAGRAM2D_WORDS_FITTING)  &&
                   (!how.dots)                               &&
                   (how.arrows)                              &&
                   (how.text == 12.0)                        &&
                   (how.ring == 2.0) );
    D_TEST_EXPECT(how.layout.gap == D_DIAGRAM2D_GAP_BOXES);
    d_diagram2d_options_of_layout(&how,
                                  D_GRAPH_LAYOUT_GRID,
                                  D_GRAPH_LAYOUT_RIGHT);
    D_TEST_EXPECT( (!how.dots) &&
                   (how.lines == D_DIAGRAM2D_LINES_STRAIGHT) );
    d_diagram2d_options_of_layout(&how,
                                  D_GRAPH_LAYOUT_SPRING,
                                  D_GRAPH_LAYOUT_RIGHT);
    D_TEST_EXPECT( (how.dots) &&
                   (how.layout.gap == D_DIAGRAM2D_GAP_DOTS) );

    // boxes, one with a size and one with a place of its own
    d_internal_tests_scene2d_car(nodes,
                                 links);
    nodes[1].half.x = 50.0;
    nodes[1].half.y = 40.0;
    nodes[2].placed = true;
    nodes[2].at.x   = 900.0;
    nodes[2].at.y   = -40.0;
    d_diagram2d_init(&diagram,
                     nodes,
                     PARTS,
                     links,
                     LINKS,
                     NULL);
    D_TEST_REQUIRE(d_diagram2d_lay(&diagram));
    D_TEST_EXPECT( (nodes[0].half.x * 2.0) > d_text2d_width("engine",
                                                            6u,
                                                            12.0,
                                                            600) );
    D_TEST_EXPECT( (nodes[1].half.x == 50.0) &&
                   (nodes[1].half.y == 40.0) );
    D_TEST_EXPECT( (nodes[2].at.x == 900.0)  &&
                   (nodes[2].at.y == -40.0)  &&
                   (diagram.box.x1 > 900.0) );
    D_TEST_EXPECT(links[1].words.shown);
    d_diagram2d_release(&diagram);

    // dots, with neither arrows nor words
    d_internal_tests_scene2d_car(nodes,
                                 links);
    how.arrows = false;
    how.words  = D_DIAGRAM2D_WORDS_NONE;
    d_diagram2d_init(&diagram,
                     nodes,
                     PARTS,
                     links,
                     LINKS,
                     &how);
    D_TEST_REQUIRE(d_diagram2d_lay(&diagram));
    D_TEST_EXPECT( (nodes[0].half.x > nodes[1].half.x)  &&
                   (nodes[1].half.x > nodes[2].half.x)  &&
                   (nodes[2].half.x == nodes[5].half.x) );
    D_TEST_EXPECT(!links[1].words.shown);

    for (uint32_t at = 0u; at < PARTS; ++at)
    {
        D_TEST_EXPECT(nodes[at].words.x0 >= nodes[at].words.x1);
    }

    d_diagram2d_wire(&diagram,
                     1u,
                     &wire);
    D_TEST_EXPECT(wire.barbs == 0.0);
    d_path2d_release(&wire.path);
    d_diagram2d_release(&diagram);

    return true;
}

/*
d_tests_scene2d_diagram_draw
  - its lines, their words and then its things are in the scene, each called
    what its row says
  - a box is a colour of its own, faint, and one with none is lined as an axis;
    a dot has paper about it
  - nothing at all is a diagram too, of no size, and so is one thing
*/
bool
d_tests_scene2d_diagram_draw(void)
{
    const struct dj_look2d look = d_internal_tests_scene2d_look();

    for (uint32_t each = 0u; each < 2u; ++each)
    {
        struct dj_diagram2d_options how;  // filled before it is read
        struct dj_diagram2d_node    nodes[PARTS];
        struct dj_diagram2d_link    links[LINKS];
        struct dj_diagram2d         diagram;
        struct dj_scene2d           scene;
        uint32_t                    texts = 0u;

        d_internal_tests_scene2d_car(nodes,
                                     links);
        d_diagram2d_options_init(&how);
        d_diagram2d_options_of_layout(
            &how,
            (each == 0u) ? D_GRAPH_LAYOUT_LAYERED : D_GRAPH_LAYOUT_CIRCLE,
            D_GRAPH_LAYOUT_RIGHT);
        d_diagram2d_init(&diagram,
                         nodes,
                         PARTS,
                         links,
                         LINKS,
                         &how);
        D_TEST_REQUIRE(d_diagram2d_lay(&diagram));
        d_scene2d_init(&scene);
        d_diagram2d_draw(&diagram,
                         &look,
                         &scene);
        D_TEST_REQUIRE(d_scene2d_finish(&scene));

        for (uint32_t at = 0u; at < scene.item_count; ++at)
        {
            texts += (scene.items[at].shape == D_SCENE2D_SHAPE_TEXT) ? 1u : 0u;
        }

        D_TEST_EXPECT(texts == (PARTS + ((links[1].words.shown) ? 1u : 0u)));

        for (uint32_t at = 0u; at < PARTS; ++at)
        {
            const struct dj_scene2d_item* group = d_scene2d_find(&scene,
                                                                 10u + at);

            D_TEST_REQUIRE( (group != NULL) &&
                            (group->hit) );

            const struct dj_scene2d_item*  body    = group + 1;
            const struct dj_scene2d_stroke outline = d_diagram2d_outline(
                                                         &diagram,
                                                         at,
                                                         &look);
            const bool                     own     = ((at % 2u) == 0u);
            const bool                     filled  = d_color_rgba_u8_equal(
                                                         body->fill.color,
                                                         nodes[at].paint.color);

            D_TEST_EXPECT(body->shape == ((each == 0u)
                                          ? D_SCENE2D_SHAPE_RECT
                                          : D_SCENE2D_SHAPE_CIRCLE));
            D_TEST_EXPECT( (body->stroke.width == outline.width) &&
                           (d_color_rgba_u8_equal(body->stroke.paint.color,
                                                  outline.paint.color)) );
            D_TEST_EXPECT(d_color_rgba_u8_equal(
                outline.paint.color,
                (each == 1u)
                                                ? look.palette.paper
                                                : (own)
                                                ? nodes[at].paint.color
                                                : look.palette.axis));
            D_TEST_EXPECT(filled == ( (each == 1u) &&
                                      (own) ));
        }

        for (uint32_t at = 0u; at < LINKS; ++at)
        {
            const struct dj_scene2d_item* line = d_scene2d_find(&scene,
                                                                20u + at);

            D_TEST_EXPECT( (line != NULL)                         &&
                           (line->shape == D_SCENE2D_SHAPE_PATH)  &&
                           (line->stroke.width == links[at].stroke.width) );
            D_TEST_EXPECT( (line != NULL) &&
                           (line < d_scene2d_find(&scene,
                                                  10u)) );
        }

        d_scene2d_release(&scene);
        d_diagram2d_release(&diagram);
    }

    struct dj_diagram2d_node one = d_diagram2d_node_of("alone",
                                                       d_scene2d_paint_none());
    struct dj_diagram2d      diagram;  // filled before it is read

    d_diagram2d_init(&diagram,
                     NULL,
                     0u,
                     NULL,
                     0u,
                     NULL);
    D_TEST_EXPECT( (d_diagram2d_lay(&diagram)) &&
                   (d_rect2d_is_none(diagram.box)) );
    d_diagram2d_release(&diagram);
    d_diagram2d_init(&diagram,
                     &one,
                     1u,
                     NULL,
                     0u,
                     NULL);
    D_TEST_EXPECT( (d_diagram2d_lay(&diagram)) &&
                   ((diagram.box.x1 - diagram.box.x0) == (one.half.x * 2.0)) );
    d_diagram2d_release(&diagram);

    return true;
}
