/*******************************************************************************
* djinterp [render]                                        scene2d_tests_nodes.c
*
* The scenes' suite, block "nodes": nodes with sockets measured and laid out
* (nodes2d.h), placed (nodes2d_tidy.h) and drawn (nodes2d_draw.h).
*
*
* requires:  C17
* path:      /tests/djinterp/modules/render/c/scene2d_tests_nodes.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.26
*******************************************************************************/
#include "./scene2d_tests.h"  // corresponding header

// std
#include <math.h>     // fabs, floor, round
#include <stdbool.h>  // bool
#include <stddef.h>   // NULL, size_t
#include <string.h>   // strcmp, strncmp, strstr
// tested
#include "../../../../../inc/djinterp/c/container/graph/graph_layout_options.h"  // dj_graph_layout_options
#include "../../../../../inc/djinterp/c/util/color/color_mix.h"  // d_color_rgba_u8_contrast
#include "../../../../../inc/djinterp/modules/render/c/affine2d.h"  // dj_rect2d
#include "../../../../../inc/djinterp/modules/render/c/look2d.h"  // d_look2d_of
#include "../../../../../inc/djinterp/modules/render/c/nodes2d.h"  // d_nodes2d_*
#include "../../../../../inc/djinterp/modules/render/c/nodes2d_draw.h"  // d_nodes2d_draw_*
#include "../../../../../inc/djinterp/modules/render/c/nodes2d_options.h"  // d_nodes2d_options_init
#include "../../../../../inc/djinterp/modules/render/c/nodes2d_tidy.h"  // d_nodes2d_arrange
#include "../../../../../inc/djinterp/modules/render/c/palette2d.h"  // d_palette2d_of_paper
#include "../../../../../inc/djinterp/modules/render/c/path2d.h"  // d_path2d_*
#include "../../../../../inc/djinterp/modules/render/c/scene2d.h"  // d_scene2d_*
#include "../../../../../inc/djinterp/modules/render/c/scene2d_draw.h"  // d_scene2d_extent, _to_surface
#include "../../../../../inc/djinterp/modules/render/c/surface2d.h"  // dj_surface2d


// NODES, LINKS, ROWS, SOCKETS
//   constants: how many nodes the graph below has, how many links, and how many
// rows and sockets all of its nodes together.
#define NODES   6u
#define LINKS   5u
#define ROWS    18u
#define SOCKETS 12u

// CUBE, NOISE, SET, JOIN, OUT, NOTE
//   constants: which of them is which.
#define CUBE  0u
#define NOISE 1u
#define SET   2u
#define JOIN  3u
#define OUT   4u
#define NOTE  5u

// MANY_NODES, MANY_LINKS, MANY_EACH
//   constants: the most nodes a graph of any kind has here, the most links, and
// the most rows and the most sockets a node of it has.
#define MANY_NODES 20u
#define MANY_LINKS 40u
#define MANY_EACH  7u

// dj_internal_tests_scene2d_graph
//   struct: a small graph, and all it is of. Its nodes are 10 and what follows,
// its links 20, its sockets 30, its frames 50, and a row's value is 60 and its
// place among all of them.
struct dj_internal_tests_scene2d_graph
{
    struct dj_nodes2d_row    rows[ROWS];
    struct dj_nodes2d_socket sockets[SOCKETS];
    struct dj_nodes2d_node   nodes[NODES];
    struct dj_nodes2d_link   links[LINKS];
    struct dj_nodes2d_frame  frames[2];
    struct dj_nodes2d        all;
};

// dj_internal_tests_scene2d_many
//   struct: a graph of any kind, and all it is of.
struct dj_internal_tests_scene2d_many
{
    struct dj_nodes2d_row    rows[MANY_NODES][MANY_EACH];
    struct dj_nodes2d_socket sockets[MANY_NODES][MANY_EACH];
    struct dj_nodes2d_node   nodes[MANY_NODES];
    struct dj_nodes2d_link   links[MANY_LINKS];
    struct dj_nodes2d_frame  frames[2];
    struct dj_nodes2d        all;
};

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
 * @brief Whether two numbers are the same but for the last of their digits.
 *
 * @param[in] _a  one.
 * @param[in] _b  the other.
 * @return true if so.
 */
static
bool
d_internal_tests_scene2d_near(
    double _a,
    double _b
)
{
    return (fabs(_a - _b) < 1e-9);
}

/**
 * @brief Fills the graph's rows and its sockets.
 *
 * @param[out] _graph  the graph.
 */
static
void
d_internal_tests_scene2d_parts(
    struct dj_internal_tests_scene2d_graph* _graph
)
{
    static const enum dj_nodes2d_form FORMS[ROWS] =
    {
        D_NODES2D_FORM_OUTPUT, D_NODES2D_FORM_MENU, D_NODES2D_FORM_GROUP,
        D_NODES2D_FORM_PART, D_NODES2D_FORM_PART, D_NODES2D_FORM_PART,
        D_NODES2D_FORM_OUTPUT, D_NODES2D_FORM_OUTPUT,
        D_NODES2D_FORM_SLIDER, D_NODES2D_FORM_NUMBER,
        D_NODES2D_FORM_OUTPUT, D_NODES2D_FORM_LABEL, D_NODES2D_FORM_COLOR,
        D_NODES2D_FORM_CHECK, D_NODES2D_FORM_TEXT,
        D_NODES2D_FORM_OUTPUT, D_NODES2D_FORM_LABEL,
        D_NODES2D_FORM_LABEL
    };
    static const char* const WORDS[ROWS][2] =
    {
        { "Mesh", "" }, { "", "Cuboid" }, { "Size", "" },
        { "X", "1.00 m" }, { "Y", "2.00 m" }, { "Z", "3.00 m" },
        { "Fac", "" }, { "Color", "" }, { "Scale", "5.00" }, { "Detail", "2.00" },
        { "Mesh", "" }, { "Mesh", "" }, { "Tint", "" }, { "Smooth", "" },
        { "Name", "a stone of no particular kind" },
        { "Mesh", "" }, { "Mesh", "" },
        { "Mesh", "" }
    };
    static const uint32_t AT[SOCKETS] =
        { 0u, 0u, 1u, 2u, 3u, 0u, 1u, 2u, 3u, 0u, 1u, 0u };
    static const bool     OUTS[SOCKETS] =
        { true, true, true, false, false, true, false, false, false, true,
          false, false };

    for (uint32_t at = 0u; at < ROWS; ++at)
    {
        _graph->rows[at]       = d_nodes2d_row_of(FORMS[at],
                                                  WORDS[at][0]);
        _graph->rows[at].value = WORDS[at][1];
        _graph->rows[at].ref   = 60u + at;
    }

    _graph->rows[8].share  = 0.25;
    _graph->rows[8].bar    = 90u;
    _graph->rows[12].color = d_color_rgba_u8_from_rgb_hex(0xC08040u);
    _graph->rows[13].on    = true;

    for (uint32_t at = 0u; at < SOCKETS; ++at)
    {
        _graph->sockets[at]     = d_nodes2d_socket_of(
                                      AT[at],
                                      OUTS[at],
                                      d_tests_scene2d_paint(0x20A070u));
        _graph->sockets[at].ref = 30u + at;
    }

    _graph->sockets[2].shape  = D_NODES2D_SHAPE_DOTTED;
    _graph->sockets[7].shape  = D_NODES2D_SHAPE_DIAMOND;
    _graph->sockets[10].shape = D_NODES2D_SHAPE_PILL;

    return;
}

/**
 * @brief Makes the graph: a cube whose mesh is given a colour by a noise, and
 *        joined to itself as it was, and a note nothing is tied to. The first
 *        two are in the first frame, and the second is about none.
 *
 * @param[out] _graph    the graph.
 * @param[in]  _options  how it is laid out and shown; may be NULL.
 */
static
void
d_internal_tests_scene2d_graph(
    struct dj_internal_tests_scene2d_graph* _graph,
    const struct dj_nodes2d_options*        _options
)
{
    static const char* const NAMES[NODES] =
        { "Cube", "Noise", "Set", "Join", "Out", "Note" };
    static const uint32_t    FIRST[NODES][2] =
        { { 0u, 0u }, { 6u, 1u }, { 10u, 5u }, { 15u, 9u }, { 17u, 11u },
          { 18u, 12u } };
    static const uint32_t    ENDS[LINKS][4] =
        { { CUBE, 0u, SET, 1u }, { NOISE, 1u, SET, 2u }, { SET, 0u, JOIN, 1u },
          { CUBE, 0u, JOIN, 1u }, { JOIN, 0u, OUT, 0u } };

    d_internal_tests_scene2d_parts(_graph);

    for (uint32_t at = 0u; at < NODES; ++at)
    {
        const uint32_t                rows    =
            ((at + 1u) < NODES) ? FIRST[at + 1u][0] : ROWS;
        const uint32_t                sockets =
            ((at + 1u) < NODES) ? FIRST[at + 1u][1] : SOCKETS;
        struct dj_nodes2d_node* const node    = &_graph->nodes[at];

        *node              = d_nodes2d_node_of(
            NAMES[at],
            d_tests_scene2d_paint(((at % 2u) == 0u) ? 0x1D725Eu : 0xE8D9A0u));
        node->rows         = &_graph->rows[0] + FIRST[at][0];
        node->row_count    = rows - FIRST[at][0];
        node->sockets      = &_graph->sockets[0] + FIRST[at][1];
        node->socket_count = sockets - FIRST[at][1];
        node->frame        = (at < 2u) ? 0u : D_NODES2D_NONE;
        node->ref          = 10u + at;
    }

    for (uint32_t at = 0u; at < LINKS; ++at)
    {
        _graph->links[at]     = d_nodes2d_link_of(
                                    ENDS[at][0],
                                    ENDS[at][1],
                                    ENDS[at][2],
                                    ENDS[at][3],
                                    d_tests_scene2d_paint(0x20A070u));
        _graph->links[at].ref = 20u + at;
    }

    for (uint32_t at = 0u; at < 2u; ++at)
    {
        _graph->frames[at].label = (at == 0u) ? "Made" : "None";
        _graph->frames[at].color = d_color_rgba_u8_from_rgb_hex(0x4060A0u);
        _graph->frames[at].ref   = 50u + at;
        _graph->frames[at].key   = 0u;
    }

    d_nodes2d_init(&_graph->all,
                   _graph->nodes,
                   NODES,
                   _graph->links,
                   LINKS,
                   _graph->frames,
                   2u,
                   _options);

    return;
}

/**
 * @brief Makes a graph of any kind: rows of every form, sockets at any of them
 *        or at none, links from any node to any, round about and to itself,
 *        some nodes shut and some with a width of their own.
 *
 * @param[out]    _many     the graph.
 * @param[in]     _options  how it is laid out and shown.
 * @param[in,out] _state    the run it is made of.
 */
static
void
d_internal_tests_scene2d_many(
    struct dj_internal_tests_scene2d_many* _many,
    const struct dj_nodes2d_options*       _options,
    uint32_t*                              _state
)
{
    static const char* const WORDS[6] =
        { "", "A", "Mesh", "Subsurface weight of all of it",
          "Gr\xC3\xB6\xC3\x9F" "e", "Iterations" };
    static const char* const VALUES[4] =
        { "", "0.5", "1,234,567.891 km", "yes" };
    const uint32_t           nodes     = 1u + d_internal_tests_scene2d_next(
                                                  _state,
                                                  MANY_NODES);
    const uint32_t           links     = d_internal_tests_scene2d_next(
                                             _state,
                                             MANY_LINKS + 1u);

    for (uint32_t at = 0u; at < nodes; ++at)
    {
        struct dj_nodes2d_node* const node  = &_many->nodes[at];
        const uint32_t                word  = d_internal_tests_scene2d_next(
                                                  _state,
                                                  6u);
        const uint32_t                frame = d_internal_tests_scene2d_next(
                                                  _state,
                                                  4u);
        const uint32_t                own   = d_internal_tests_scene2d_next(
                                                  _state,
                                                  3u);
        const uint32_t                wide  = d_internal_tests_scene2d_next(
                                                  _state,
                                                  160u);

        *node              = d_nodes2d_node_of(
                                 WORDS[word],
                                 d_tests_scene2d_paint(0x405060u * (at + 1u)));
        node->rows         = _many->rows[at];
        node->row_count    = d_internal_tests_scene2d_next(_state,
                                                           MANY_EACH + 1u);
        node->sockets      = _many->sockets[at];
        node->socket_count = d_internal_tests_scene2d_next(_state,
                                                           MANY_EACH + 1u);
        node->frame        = (frame == 0u) ? 0u : D_NODES2D_NONE;
        node->width        = (own == 0u) ? (90.0 + (double)wide) : 0.0;
        node->shut         = (d_internal_tests_scene2d_next(_state,
                                                            4u) == 0u);
        node->ref          = 1000u + at;

        for (uint32_t each = 0u; each < MANY_EACH; ++each)
        {
            struct dj_nodes2d_row* const    row    = &_many->rows[at][each];
            struct dj_nodes2d_socket* const socket = &_many->sockets[at][each];
            const uint32_t                  form   =
                d_internal_tests_scene2d_next(_state,
                                              10u);
            const uint32_t                  label  =
                d_internal_tests_scene2d_next(_state,
                                              6u);
            const uint32_t                  value  =
                d_internal_tests_scene2d_next(_state,
                                              4u);
            const uint32_t                  share  =
                d_internal_tests_scene2d_next(_state,
                                              140u);
            const uint32_t                  side   =
                d_internal_tests_scene2d_next(_state,
                                              2u);
            const uint32_t                  stands =
                d_internal_tests_scene2d_next(_state,
                                              MANY_EACH + 1u);

            *row          = d_nodes2d_row_of((enum dj_nodes2d_form)form,
                                             WORDS[label]);
            row->value    = VALUES[value];
            row->share    = ((double)share / 100.0) - 0.2;
            row->on       = (d_internal_tests_scene2d_next(_state,
                                                           2u) == 0u);
            *socket       = d_nodes2d_socket_of(
                                stands,
                                (side == 0u),
                                d_tests_scene2d_paint(0x20A070u));
            socket->shape =
                (enum dj_nodes2d_shape)d_internal_tests_scene2d_next(_state,
                                                                     4u);
        }
    }

    for (uint32_t at = 0u; at < links; ++at)
    {
        const uint32_t from   = d_internal_tests_scene2d_next(_state,
                                                              nodes);
        const uint32_t to     = d_internal_tests_scene2d_next(_state,
                                                              nodes);
        const uint32_t leaves = d_internal_tests_scene2d_next(_state,
                                                              MANY_EACH);
        const uint32_t enters = d_internal_tests_scene2d_next(_state,
                                                              MANY_EACH);

        _many->links[at]     = d_nodes2d_link_of(
                                   from,
                                   leaves,
                                   to,
                                   enters,
                                   d_tests_scene2d_paint(0x20A070u));
        _many->links[at].ref = 2000u + at;
    }

    _many->frames[0].label = WORDS[3];
    _many->frames[0].color = d_color_rgba_u8_from_rgb_hex(0x4060A0u);
    _many->frames[0].ref   = 3000u;
    _many->frames[0].key   = 0u;
    d_nodes2d_init(&_many->all,
                   _many->nodes,
                   nodes,
                   _many->links,
                   links,
                   _many->frames,
                   1u,
                   _options);

    return;
}

/**
 * @brief Whether no two nodes lie over each other.
 *
 * @param[in] _nodes  the nodes, laid out.
 * @return true if so.
 */
static
bool
d_internal_tests_scene2d_apart(
    const struct dj_nodes2d* _nodes
)
{
    bool apart = true;

    for (uint32_t at = 0u; at < _nodes->node_count; ++at)
    {
        for (uint32_t before = 0u; before < at; ++before)
        {
            const struct dj_rect2d one = d_nodes2d_node_box(&_nodes->nodes[at]);
            const struct dj_rect2d two =
                d_nodes2d_node_box(&_nodes->nodes[before]);

            apart = ( (apart) &&
                      ( (one.x1 <= two.x0)  ||
                        (two.x1 <= one.x0)  ||
                        (one.y1 <= two.y0)  ||
                        (two.y1 <= one.y0) ) );
        }
    }

    return apart;
}

/**
 * @brief Whether a box is in another, but for a little.
 *
 * @param[in] _of      the one.
 * @param[in] _little  how much.
 * @param[in] _in      the other.
 * @return true if so.
 */
static
bool
d_internal_tests_scene2d_is_in(
    struct dj_rect2d _of,
    struct dj_rect2d _in,
    double           _little
)
{
    return ( (_of.x0 >= (_in.x0 - _little))  &&
             (_of.y0 >= (_in.y0 - _little))  &&
             (_of.x1 <= (_in.x1 + _little))  &&
             (_of.y1 <= (_in.y1 + _little)) );
}

/**
 * @brief A look whose every part has a role: 1 for the canvas, and so on.
 *
 * @param[in] _paper  the paper's colour.
 * @return it.
 */
static
struct dj_nodes2d_look
d_internal_tests_scene2d_look(
    uint32_t _paper
)
{
    static const struct dj_nodes2d_roles ROLES =
        { 1u, 2u, 3u, 4u, 5u, 6u, 7u, 8u, 9u, 10u, 11u, 12u, 13u, 14u, 15u };
    const struct dj_palette2d            palette =
        d_palette2d_of_paper(d_color_rgba_u8_from_rgb_hex(_paper));
    const struct dj_look2d               picture = d_look2d_of(&palette);
    struct dj_nodes2d_look               look    = d_nodes2d_look_of(&picture);

    look.roles = ROLES;

    return look;
}

/*
d_tests_scene2d_nodes_measured
  - 26 for the header, 5 over the rows and 8 under them; a row is 22 high, a
    choice 24, a part of a box 20, and 3 are under the last of them
  - one that many links end at is 8 higher
  - rows stand one under another, and a socket at the middle of its own, the
    outputs at the right
  - a node with neither is its header, and so is one that is shut, whose sockets
    are in it, in their order, however many
  - a node has its own width where it says one
*/
bool
d_tests_scene2d_nodes_measured(void)
{
    struct dj_internal_tests_scene2d_graph graph;  // filled before it is read

    d_internal_tests_scene2d_graph(&graph,
                                   NULL);
    d_nodes2d_measure(&graph.all);
    D_TEST_EXPECT( (graph.nodes[CUBE].size.x == 150.0) &&
                   (graph.nodes[CUBE].size.y == 170.0) );
    D_TEST_EXPECT( (graph.nodes[JOIN].size.y == 91.0) &&
                   (graph.nodes[OUT].size.y == 61.0) );
    D_TEST_EXPECT( (graph.nodes[NOTE].size.x == 150.0) &&
                   (graph.nodes[NOTE].size.y == 26.0) );
    D_TEST_EXPECT( (graph.rows[0].y == 31.0)       &&
                   (graph.rows[1].height == 24.0)  &&
                   (graph.rows[4].height == 20.0) );

    for (uint32_t at = 0u; at < NODES; ++at)
    {
        const struct dj_nodes2d_node* const node = &graph.nodes[at];

        for (uint32_t each = 1u; each < node->row_count; ++each)
        {
            D_TEST_EXPECT(node->rows[each].y ==
                          (node->rows[each - 1u].y +
                           node->rows[each - 1u].height));
        }

        for (uint32_t each = 0u; each < node->socket_count; ++each)
        {
            const struct dj_nodes2d_socket* const socket = &node->sockets[each];
            const struct dj_nodes2d_row* const    row    =
                &node->rows[socket->row];

            D_TEST_EXPECT(socket->at.x == ((socket->output) ? 150.0 : 0.0));
            D_TEST_EXPECT(socket->at.y == (row->y + (row->height / 2.0)));
        }
    }

    // all of the graph's sockets on one node, the first of them at no row
    graph.all.node_count           = 1u;
    graph.all.link_count           = 0u;
    graph.nodes[CUBE].width        = 220.0;
    graph.nodes[CUBE].socket_count = SOCKETS;
    graph.sockets[0].row           = 99u;
    d_nodes2d_measure(&graph.all);
    D_TEST_EXPECT( (graph.nodes[CUBE].size.x == 220.0)  &&
                   (graph.sockets[0].at.x == 220.0)     &&
                   (graph.sockets[0].at.y == 13.0) );
    graph.nodes[CUBE].shut = true;
    d_nodes2d_measure(&graph.all);
    D_TEST_EXPECT( (graph.nodes[CUBE].size.x == 220.0) &&
                   (graph.nodes[CUBE].size.y == 26.0) );

    double before[2] = { 0.0, 0.0 };

    for (uint32_t at = 0u; at < SOCKETS; ++at)
    {
        double* const last = &before[(graph.sockets[at].output) ? 1 : 0];

        D_TEST_EXPECT( (graph.sockets[at].at.y >= 5.0)   &&
                       (graph.sockets[at].at.y <= 21.0)  &&
                       (graph.sockets[at].at.y > *last) );
        *last = graph.sockets[at].at.y;
    }

    return true;
}

/*
d_tests_scene2d_nodes_ends
  - a socket knows how many links it has, and a link how many come before it
  - those that end at a socket for any number of them are spread down it, in
    their order; at any other they end at its middle, and so they do where its
    node is shut
  - a link whose socket is not there is at its node's corner
  - one leaves and arrives level, its handles never under 40; or it is straight
*/
bool
d_tests_scene2d_nodes_ends(void)
{
    // filled before they are read
    struct dj_internal_tests_scene2d_graph graph;
    struct dj_point2d                      from[2];
    struct dj_point2d                      to[2];
    struct dj_path2d                       path;

    d_internal_tests_scene2d_graph(&graph,
                                   NULL);
    D_TEST_REQUIRE(d_nodes2d_lay(&graph.all));
    D_TEST_EXPECT( (graph.sockets[0].links == 2u)   &&
                   (graph.sockets[10].links == 2u)  &&
                   (graph.sockets[3].links == 0u) );
    D_TEST_EXPECT( (graph.links[2].before == 0u) &&
                   (graph.links[3].before == 1u) );

    const struct dj_point2d middle = d_nodes2d_point(&graph.all,
                                                     JOIN,
                                                     1u);

    for (uint32_t each = 0u; each < 3u; ++each)
    {
        const double apart = (each == 0u) ? 6.0 : 0.0;

        graph.sockets[10].shape =
            (each == 1u) ? D_NODES2D_SHAPE_CIRCLE : D_NODES2D_SHAPE_PILL;
        graph.nodes[JOIN].shut  = (each == 2u);
        d_nodes2d_measure(&graph.all);

        const struct dj_point2d here = d_nodes2d_point(&graph.all,
                                                       JOIN,
                                                       1u);

        d_nodes2d_ends(&graph.all,
                       2u,
                       &from[0],
                       &to[0]);
        d_nodes2d_ends(&graph.all,
                       3u,
                       &from[1],
                       &to[1]);
        D_TEST_EXPECT( (from[0].x == (graph.nodes[SET].at.x + 150.0)) &&
                       (from[1].x == (graph.nodes[CUBE].at.x + 150.0)) );
        D_TEST_EXPECT( (to[0].x == middle.x) &&
                       (to[1].x == middle.x) );
        D_TEST_EXPECT( (d_internal_tests_scene2d_near(to[0].y,
                                                      here.y - apart)) &&
                       (d_internal_tests_scene2d_near(to[1].y,
                                                      here.y + apart)) );
    }

    graph.links[4].to_socket = D_NODES2D_NONE;
    d_nodes2d_measure(&graph.all);
    d_nodes2d_ends(&graph.all,
                   4u,
                   &from[0],
                   &to[0]);
    D_TEST_EXPECT( (to[0].x == graph.nodes[OUT].at.x)  &&
                   (to[0].y == graph.nodes[OUT].at.y)  &&
                   (graph.sockets[11].links == 0u) );
    D_TEST_EXPECT( (d_nodes2d_socket_at(&graph.all,
                                        OUT,
                                        0u) == &graph.sockets[11]) &&
                   (d_nodes2d_socket_at(&graph.all,
                                        OUT,
                                        1u) == NULL) );

    // to the right, and back
    from[0].x = 0.0;
    from[0].y = 10.0;
    to[0].x   = 200.0;
    to[0].y   = 60.0;
    d_path2d_init(&path);
    d_nodes2d_add_link(&graph.all.how,
                       from[0],
                       to[0],
                       &path);
    D_TEST_REQUIRE( (path.verb_count == 2u) &&
                    (path.point_count == 4u) );
    D_TEST_EXPECT( (path.points[1].x == 100.0)  &&
                   (path.points[1].y == 10.0)   &&
                   (path.points[2].x == 100.0)  &&
                   (path.points[2].y == 60.0) );
    d_path2d_release(&path);
    to[0].x = -10.0;
    d_nodes2d_add_link(&graph.all.how,
                       from[0],
                       to[0],
                       &path);
    D_TEST_REQUIRE(path.point_count == 4u);
    D_TEST_EXPECT( (path.points[1].x == 40.0) &&
                   (path.points[2].x == -50.0) );
    d_path2d_release(&path);
    graph.all.how.straight = true;
    d_nodes2d_add_link(&graph.all.how,
                       from[0],
                       to[0],
                       &path);
    D_TEST_EXPECT( (path.verb_count == 2u) &&
                   (path.point_count == 2u) );
    d_path2d_release(&path);

    return true;
}

/*
d_tests_scene2d_nodes_tidied
  - each link runs to the right, with the room there is between columns
  - a source stands just before what reads it first, and what gives nothing
    stands last
  - a node is level with the link into it from the nearest column, where it is
    the first there
  - a node that was placed stays where it was, and changes where no other goes;
    unless all are to be placed afresh
  - where links go round about, only the one that closes the circle runs back,
    and no column is left empty
*/
bool
d_tests_scene2d_nodes_tidied(void)
{
    // filled before they are read
    struct dj_internal_tests_scene2d_graph graph;
    struct dj_point2d                      first[NODES];

    d_internal_tests_scene2d_graph(&graph,
                                   NULL);
    D_TEST_REQUIRE(d_nodes2d_lay(&graph.all));
    D_TEST_EXPECT(d_internal_tests_scene2d_apart(&graph.all));

    for (uint32_t at = 0u; at < LINKS; ++at)
    {
        const struct dj_rect2d one =
            d_nodes2d_node_box(&graph.nodes[graph.links[at].from]);
        const struct dj_rect2d two =
            d_nodes2d_node_box(&graph.nodes[graph.links[at].to]);

        D_TEST_EXPECT(two.x0 >= (one.x1 + 60.0));
    }

    for (uint32_t at = 0u; at < NODES; ++at)
    {
        first[at] = graph.nodes[at].at;
        D_TEST_EXPECT( (d_internal_tests_scene2d_near(
                            first[at].x,
                            round(first[at].x / 10.0) * 10.0)) &&
                       (d_internal_tests_scene2d_near(
                            first[at].y,
                            round(first[at].y / 10.0) * 10.0)) );
        D_TEST_EXPECT(first[at].x <= graph.nodes[OUT].at.x);
    }

    D_TEST_EXPECT( (first[CUBE].x == first[NOISE].x)  &&
                   (first[SET].x > first[CUBE].x)     &&
                   (first[JOIN].x > first[SET].x) );
    D_TEST_EXPECT(fabs(d_nodes2d_point(&graph.all,
                                       SET,
                                       0u).y - d_nodes2d_point(&graph.all,
                                                               JOIN,
                                                               1u).y) <= 10.0);
    D_TEST_EXPECT(fabs(d_nodes2d_point(&graph.all,
                                       JOIN,
                                       0u).y - d_nodes2d_point(&graph.all,
                                                               OUT,
                                                               0u).y) <= 10.0);

    // one of them where somebody put it
    graph.nodes[SET].placed = true;
    graph.nodes[SET].at.x   = -500.5;
    graph.nodes[SET].at.y   = 333.25;
    D_TEST_REQUIRE(d_nodes2d_lay(&graph.all));

    for (uint32_t at = 0u; at < NODES; ++at)
    {
        const struct dj_point2d wanted = { -500.5, 333.25 };
        const struct dj_point2d here   = (at == SET) ? wanted : first[at];

        D_TEST_EXPECT( (graph.nodes[at].at.x == here.x) &&
                       (graph.nodes[at].at.y == here.y) );
    }

    graph.all.how.afresh = true;
    D_TEST_REQUIRE(d_nodes2d_lay(&graph.all));
    D_TEST_EXPECT( (graph.nodes[SET].at.x == first[SET].x) &&
                   (graph.nodes[SET].at.y == first[SET].y) );

    // on no grid, and round about: one link runs back, and there is no more
    // room between columns than there was
    graph.all.how.grid  = 0.0;
    graph.links[3].from = JOIN;
    graph.links[3].to   = CUBE;
    D_TEST_REQUIRE(d_nodes2d_lay(&graph.all));
    D_TEST_EXPECT(d_internal_tests_scene2d_apart(&graph.all));

    uint32_t forward = 0u;

    for (uint32_t at = 0u; at < LINKS; ++at)
    {
        forward +=
            (graph.nodes[graph.links[at].from].at.x <
             graph.nodes[graph.links[at].to].at.x)
            ? 1u
            : 0u;
    }

    D_TEST_EXPECT(forward == (LINKS - 1u));

    for (uint32_t at = 0u; at < NODES; ++at)
    {
        const double here = graph.nodes[at].at.x;
        bool         next = (here == 0.0);

        for (uint32_t before = 0u; before < NODES; ++before)
        {
            next = ( (next) ||
                     (d_internal_tests_scene2d_near(graph.nodes[before].at.x,
                                                    here - 220.0)) );
        }

        D_TEST_EXPECT(next);
    }

    return true;
}

/*
d_tests_scene2d_nodes_circles
  - of two circles and what is between them, one link of each runs back, and
    none that is in neither: a node that feeds much stands after what feeds it
*/
bool
d_tests_scene2d_nodes_circles(void)
{
    // 0 and 1 feed each other, 0 feeds 2, which feeds much, and 3 and 6 each
    // other
    static const uint32_t ENDS[10][2] =
        { { 0u, 1u }, { 1u, 0u }, { 0u, 2u }, { 2u, 3u }, { 2u, 4u },
          { 2u, 5u }, { 3u, 6u }, { 4u, 6u }, { 5u, 6u }, { 6u, 3u } };
    const struct dj_scene2d_paint paint =
        d_scene2d_paint_solid(d_color_rgba_u8_from_rgb_hex(0x336699u),
                              0u);
    struct dj_nodes2d_node        nodes[7];
    struct dj_nodes2d_link        links[10];
    struct dj_nodes2d             all;  // begun before it is read
    uint32_t                      back  = 0u;

    for (uint32_t at = 0u; at < 7u; ++at)
    {
        nodes[at] = d_nodes2d_node_of("node",
                                      paint);
    }

    for (uint32_t at = 0u; at < 10u; ++at)
    {
        links[at] = d_nodes2d_link_of(ENDS[at][0],
                                      D_NODES2D_NONE,
                                      ENDS[at][1],
                                      D_NODES2D_NONE,
                                      paint);
    }

    d_nodes2d_init(&all,
                   nodes,
                   7u,
                   links,
                   10u,
                   NULL,
                   0u,
                   NULL);
    D_TEST_REQUIRE(d_nodes2d_lay(&all));

    for (uint32_t at = 0u; at < 10u; ++at)
    {
        const bool runs = (nodes[ENDS[at][0]].at.x < nodes[ENDS[at][1]].at.x);

        back += (runs) ? 0u : 1u;
        D_TEST_EXPECT( (runs)      ||
                       (at <= 1u)  ||
                       (at == 6u)  ||
                       (at == 9u) );
    }

    D_TEST_EXPECT(back == 2u);

    return true;
}

/*
d_tests_scene2d_nodes_arranged
  - no two nodes lie over each other, whatever places them
  - a node that was placed stays where it was
  - in layers each link runs to the right, as far as the options say
  - nothing at all is laid out as well as something
*/
bool
d_tests_scene2d_nodes_arranged(void)
{
    // filled before they are read
    struct dj_internal_tests_scene2d_graph graph;
    struct dj_graph_layout_options         options;
    struct dj_nodes2d_options              how;

    for (uint32_t each = 0u; each < 7u; ++each)
    {
        d_graph_layout_options_init(&options);
        options.kind = (enum dj_graph_layout_kind)(each % 6u);
        d_internal_tests_scene2d_graph(&graph,
                                       NULL);
        d_nodes2d_measure(&graph.all);
        D_TEST_REQUIRE(d_nodes2d_arrange(&graph.all,
                                         (each < 6u) ? &options : NULL));
        D_TEST_EXPECT(d_internal_tests_scene2d_apart(&graph.all));
        graph.nodes[OUT].placed = true;
        graph.nodes[OUT].at.x   = -7.5;
        graph.nodes[OUT].at.y   = 900.25;
        D_TEST_REQUIRE(d_nodes2d_arrange(&graph.all,
                                         (each < 6u) ? &options : NULL));
        D_TEST_EXPECT( (graph.nodes[OUT].at.x == -7.5) &&
                       (graph.nodes[OUT].at.y == 900.25) );
    }

    d_nodes2d_options_init(&how);
    how.layout     = D_NODES2D_LAYOUT_LAYERED;
    how.column_gap = 90.0;
    d_internal_tests_scene2d_graph(&graph,
                                   &how);
    D_TEST_REQUIRE(d_nodes2d_lay(&graph.all));
    D_TEST_EXPECT(d_internal_tests_scene2d_apart(&graph.all));

    for (uint32_t at = 0u; at < LINKS; ++at)
    {
        D_TEST_EXPECT(graph.nodes[graph.links[at].to].at.x >=
                      (graph.nodes[graph.links[at].from].at.x + 150.0 + 90.0 -
                       1e-6));
    }

    for (uint32_t each = 0u; each < 2u; ++each)
    {
        how.layout = (enum dj_nodes2d_layout)each;
        d_nodes2d_init(&graph.all,
                       NULL,
                       0u,
                       NULL,
                       0u,
                       NULL,
                       0u,
                       &how);
        D_TEST_EXPECT( (d_nodes2d_lay(&graph.all)) &&
                       (d_rect2d_is_none(graph.all.box)) );
    }

    return true;
}

/*
d_tests_scene2d_nodes_any
  - they have places, no two lie over each other, and all of it is in the box it
    is said to be, links that run back too
  - laid out again it is the same
  - every node and every link is drawn once, and nothing of a node outside it
    but its sockets
*/
bool
d_tests_scene2d_nodes_any(void)
{
    const struct dj_nodes2d_look look  =
        d_internal_tests_scene2d_look(0xFFFFFFu);
    uint32_t                     state = 20261225u;

    for (uint32_t each = 0u; each < 600u; ++each)
    {
        // filled before they are read
        struct dj_internal_tests_scene2d_many many;
        struct dj_nodes2d_options             how;
        struct dj_scene2d                     scene;

        d_nodes2d_options_init(&how);
        how.layout  = (enum dj_nodes2d_layout)(each % 2u);
        how.shadows = false;
        how.values  = ((each % 5u) != 0u);
        d_internal_tests_scene2d_many(&many,
                                      &how,
                                      &state);
        D_TEST_REQUIRE(d_nodes2d_lay(&many.all));
        D_TEST_EXPECT(d_internal_tests_scene2d_apart(&many.all));

        const struct dj_rect2d  box  = many.all.box;
        const struct dj_point2d last = many.nodes[many.all.node_count - 1u].at;

        D_TEST_REQUIRE(d_nodes2d_lay(&many.all));
        D_TEST_EXPECT( (many.all.box.x0 == box.x0)  &&
                       (many.all.box.y0 == box.y0)  &&
                       (many.all.box.x1 == box.x1)  &&
                       (many.all.box.y1 == box.y1) );
        D_TEST_EXPECT( (many.nodes[many.all.node_count - 1u].at.x == last.x) &&
                       (many.nodes[many.all.node_count - 1u].at.y == last.y) );
        d_scene2d_init(&scene);
        d_scene2d_set_view(&scene,
                           box.x0,
                           box.y0,
                           box.x1 - box.x0,
                           box.y1 - box.y0);
        d_nodes2d_draw(&many.all,
                       &look,
                       &scene);
        D_TEST_REQUIRE(d_scene2d_finish(&scene));
        D_TEST_EXPECT( (d_scene2d_count(&scene,
                                        6u) == many.all.node_count) &&
                       (d_scene2d_count(&scene,
                                        4u) == many.all.link_count) );

        for (uint32_t at = 0u; at < many.all.link_count; ++at)
        {
            const struct dj_scene2d_item* const line = d_scene2d_find(
                                                           &scene,
                                                           2000u + at);

            D_TEST_REQUIRE(line != NULL);

            const struct dj_path2d path = d_scene2d_path_of(&scene,
                                                            line);

            D_TEST_EXPECT(d_internal_tests_scene2d_is_in(d_path2d_bounds(&path),
                                                         box,
                                                         1e-6));
        }

        for (uint32_t at = 0u; at < many.all.node_count; ++at)
        {
            const struct dj_scene2d_item* const group = d_scene2d_find(
                                                            &scene,
                                                            1000u + at);
            const struct dj_rect2d              own   =
                d_nodes2d_node_box(&many.nodes[at]);

            D_TEST_REQUIRE(group != NULL);
            D_TEST_EXPECT(d_internal_tests_scene2d_is_in(own,
                                                         box,
                                                         1e-6));
            D_TEST_EXPECT(d_internal_tests_scene2d_is_in(d_scene2d_extent(
                &scene,
                group,
                d_affine2d_identity(),
                NULL),
                                                         own,
                                                         9.0));
        }

        d_scene2d_release(&scene);
    }

    return true;
}

/*
d_tests_scene2d_nodes_framed
  - it is about them with 18 at its sides and under them, and 40 above for its
    name
  - it is in the box all of it is in, and moves as they do
  - one about no node has no box and is not drawn
  - a name that is longer than the frame is cut
*/
bool
d_tests_scene2d_nodes_framed(void)
{
    const struct dj_nodes2d_look           look =
        d_internal_tests_scene2d_look(0xFFFFFFu);
    // filled before they are read
    struct dj_internal_tests_scene2d_graph graph;
    struct dj_scene2d                      scene;

    d_internal_tests_scene2d_graph(&graph,
                                   NULL);
    graph.frames[0].label =
        "What is made of nothing at all, and the noise that colours it";
    D_TEST_REQUIRE(d_nodes2d_lay(&graph.all));

    const struct dj_rect2d two = d_rect2d_join(
                                     d_nodes2d_node_box(&graph.nodes[CUBE]),
                                     d_nodes2d_node_box(&graph.nodes[NOISE]));
    const struct dj_rect2d box = d_nodes2d_frame_box(&graph.all,
                                                     0u);

    D_TEST_EXPECT( (box.x0 == (two.x0 - 18.0))  &&
                   (box.y0 == (two.y0 - 40.0))  &&
                   (box.x1 == (two.x1 + 18.0))  &&
                   (box.y1 == (two.y1 + 18.0)) );
    D_TEST_EXPECT(d_internal_tests_scene2d_is_in(box,
                                                 graph.all.box,
                                                 0.0));
    D_TEST_EXPECT(d_rect2d_is_none(d_nodes2d_frame_box(&graph.all,
                                                       1u)));
    graph.nodes[CUBE].at.x -= 100.0;
    D_TEST_EXPECT(d_nodes2d_frame_box(&graph.all,
                                      0u).x0 == (box.x0 - 100.0));
    graph.nodes[CUBE].at.x += 100.0;
    d_scene2d_init(&scene);
    d_nodes2d_draw(&graph.all,
                   &look,
                   &scene);
    D_TEST_REQUIRE(d_scene2d_finish(&scene));

    const struct dj_scene2d_item* const frame = d_scene2d_find(&scene,
                                                               50u);

    D_TEST_REQUIRE( (frame != NULL) &&
                    (d_scene2d_find(&scene,
                                    51u) == NULL) );
    D_TEST_EXPECT( (frame->x == box.x0)  &&
                   (frame->y == box.y0)  &&
                   (frame->role == 3u) );
    D_TEST_EXPECT(strstr(d_scene2d_text_of(&scene,
                                           frame + 2),
                         "\xE2\x80\xA6") != NULL);
    D_TEST_EXPECT(d_internal_tests_scene2d_is_in(d_scene2d_extent(
                                                     &scene,
                                                     frame,
                                                     d_affine2d_identity(),
                                                     NULL),
                                                 box,
                                                 2.0));
    d_scene2d_release(&scene);

    return true;
}

/*
d_tests_scene2d_nodes_looked
  - a name on a node, a value in its field and a choice in its box can be read,
    and so can what is on a header, light or dark
  - a tick can be seen on its box, and a node on its canvas has a line about it
    that can be told from both
  - no part has a role that nobody gave it
*/
bool
d_tests_scene2d_nodes_looked(void)
{
    uint32_t state = 7u;

    for (uint32_t each = 0u; each < 40u; ++each)
    {
        const uint32_t               high    = d_internal_tests_scene2d_next(
                                                   &state,
                                                   4096u);
        const uint32_t               low     = d_internal_tests_scene2d_next(
                                                   &state,
                                                   4096u);
        const uint32_t               any     = (high << 12) | low;
        const uint32_t               paper   =
            (each == 0u) ? 0xFFFFFFu : (each == 1u) ? 0x14171Au : any;
        const struct dj_palette2d    palette =
            d_palette2d_of_paper(d_color_rgba_u8_from_rgb_hex(paper));
        const struct dj_look2d       picture = d_look2d_of(&palette);
        const struct dj_nodes2d_look look    = d_nodes2d_look_of(&picture);
        const double                 plain   = d_color_rgba_u8_contrast(
                                                   palette.paper,
                                                   palette.ink);
        const double                 name    = d_color_rgba_u8_contrast(
                                                   look.paints.body.color,
                                                   look.paints.text.color);
        const double                 value   =
            d_color_rgba_u8_contrast(look.paints.field.color,
                                     look.paints.field_text.color);
        const double                 label   = d_color_rgba_u8_contrast(
            look.paints.field.color,
            look.paints.field_label.color);
        const double                 choice  =
            d_color_rgba_u8_contrast(look.paints.menu.color,
                                     look.paints.field_text.color);
        const double                 tick    = d_color_rgba_u8_contrast(
                                                   look.paints.check.color,
                                                   look.paints.tick.color);

        // as well as on the paper, but for the shade between
        D_TEST_EXPECT( (name > (plain * 0.75))   &&
                       (value > (plain * 0.55))  &&
                       (choice > (plain * 0.55)) );
        D_TEST_EXPECT(tick >= 3.0);
        D_TEST_EXPECT(!d_color_rgba_u8_equal(look.paints.outline.color,
                                             look.paints.body.color));
        D_TEST_EXPECT(!d_color_rgba_u8_equal(look.paints.outline.color,
                                             look.paints.canvas.color));
        D_TEST_EXPECT( (look.roles.canvas == 0u)  &&
                       (look.roles.node == 0u)    &&
                       (look.roles.swatch == 0u) );

        if (each < 2u)
        {
            D_TEST_EXPECT( (value >= 7.0) &&
                           (label >= 3.0) );
        }
    }

    return true;
}

/*
d_tests_scene2d_nodes_drawn
  - frames are under links, links under nodes, and a node is a group at its
    corner
  - a slider is as full as its share, and never fuller than full
  - a truth is ticked where it is one, a colour is its own, a choice is what is
    chosen
  - words are cut at half the node, and numbers whole
  - where values are not shown their names are, and parts of a box are not
  - a node that is shut has its header and its sockets, and one that is picked a
    stronger line
*/
bool
d_tests_scene2d_nodes_drawn(void)
{
    const struct dj_nodes2d_look           look =
        d_internal_tests_scene2d_look(0xFFFFFFu);
    // filled before they are read
    struct dj_internal_tests_scene2d_graph graph;
    struct dj_scene2d                      scene;

    d_internal_tests_scene2d_graph(&graph,
                                   NULL);
    graph.nodes[NOISE].picked = true;
    graph.nodes[SET].picked   = true;
    graph.nodes[SET].active   = true;
    graph.nodes[OUT].shut     = true;
    D_TEST_REQUIRE(d_nodes2d_lay(&graph.all));

    for (uint32_t each = 0u; each < 3u; ++each)
    {
        const bool values = (each != 1u);

        graph.all.how.values = values;
        graph.rows[8].share  = (each == 2u) ? 7.0 : 0.25;
        d_scene2d_init(&scene);
        d_nodes2d_draw(&graph.all,
                       &look,
                       &scene);
        D_TEST_REQUIRE(d_scene2d_finish(&scene));
        D_TEST_EXPECT( (d_scene2d_find(&scene,
                                       50u) < d_scene2d_find(&scene,
                                                             20u)) &&
                       (d_scene2d_find(&scene,
                                       24u) < d_scene2d_find(&scene,
                                                             10u)) );

        for (uint32_t at = 0u; at < NODES; ++at)
        {
            const struct dj_scene2d_item* const group =
                d_scene2d_find(&scene,
                               10u + at);

            D_TEST_REQUIRE( (group != NULL)  &&
                            (group->hit)     &&
                            (group->role == 6u) );
            D_TEST_EXPECT( (group->x == graph.nodes[at].at.x) &&
                           (group->y == graph.nodes[at].at.y) );
            D_TEST_EXPECT( (group[1].width == graph.nodes[at].size.x) &&
                           (group[1].height == graph.nodes[at].size.y) );
            D_TEST_EXPECT(d_color_rgba_u8_equal(
                group[1].stroke.paint.color,
                (at == SET)
                                                ? look.paints.active.color
                                                : (at == NOISE)
                                                ? look.paints.picked.color
                                                : look.paints.outline.color));
            D_TEST_EXPECT(group[1].stroke.width == (( (at == SET) ||
                                                      (at == NOISE) )
                                                    ? 2.0
                                                    : 1.0));
        }

        for (uint32_t at = 0u; at < SOCKETS; ++at)
        {
            const struct dj_scene2d_item* const socket = d_scene2d_find(
                                                             &scene,
                                                             30u + at);

            D_TEST_REQUIRE( (socket != NULL) &&
                            (socket->role == 11u) );
            D_TEST_EXPECT(socket->shape == ( (at == 2u)
                                             ? D_SCENE2D_SHAPE_GROUP
                                             : (at == 7u)
                                             ? D_SCENE2D_SHAPE_PATH
                                             : (at == 10u)
                                             ? D_SCENE2D_SHAPE_RECT
                                             : D_SCENE2D_SHAPE_CIRCLE ));
        }

        const struct dj_scene2d_item* const bar    = d_scene2d_find(&scene,
                                                                    90u);
        const struct dj_scene2d_item* const swatch = d_scene2d_find(&scene,
                                                                    72u);
        const struct dj_scene2d_item* const check  = d_scene2d_find(&scene,
                                                                    73u);
        const struct dj_scene2d_item* const words  = d_scene2d_find(&scene,
                                                                    74u);
        const struct dj_scene2d_item* const number = d_scene2d_find(&scene,
                                                                    68u);

        D_TEST_EXPECT( (swatch != NULL) &&
                       (d_color_rgba_u8_equal(swatch->fill.color,
                                              graph.rows[12].color)) );
        D_TEST_EXPECT( (check != NULL)                                   &&
                       (d_color_rgba_u8_equal(check->fill.color,
                                              look.paints.check.color))  &&
                       (check[1].shape == D_SCENE2D_SHAPE_PATH) );
        D_TEST_EXPECT( (d_scene2d_count(&scene,
                                        12u) == ((values) ? 6u : 0u)) &&
                       (d_scene2d_count(&scene,
                                        13u) == ((values) ? 1u : 0u)) );
        D_TEST_EXPECT( (bar != NULL) == (values) );

        if (values)
        {
            D_TEST_REQUIRE( (bar != NULL)    &&
                            (words != NULL)  &&
                            (number != NULL) );
            D_TEST_EXPECT(d_internal_tests_scene2d_near(
                              bar->width,
                              (each == 2u) ? 130.0 : 32.5));
            D_TEST_EXPECT(strcmp(d_scene2d_text_of(&scene,
                                                   number),
                                 "5.00") == 0);
            D_TEST_EXPECT( (strncmp(d_scene2d_text_of(&scene,
                                                      words),
                                    "a stone",
                                    7u) == 0) &&
                           (strstr(d_scene2d_text_of(&scene,
                                                     words),
                                   "\xE2\x80\xA6") != NULL) );
        }

        d_scene2d_release(&scene);
    }

    return true;
}

/*
d_tests_scene2d_nodes_pilled
  - each is as wide as its name wants and 34 high
  - links begin and end at the middles of their sides, and none has a line under
    it
  - nothing of a row is drawn, and no socket
*/
bool
d_tests_scene2d_nodes_pilled(void)
{
    const struct dj_nodes2d_look           look =
        d_internal_tests_scene2d_look(0x14171Au);
    // filled before they are read
    struct dj_internal_tests_scene2d_graph graph;
    struct dj_nodes2d_options              how;
    struct dj_scene2d                      scene;

    d_nodes2d_options_init(&how);
    how.pills = true;
    d_internal_tests_scene2d_graph(&graph,
                                   &how);
    D_TEST_REQUIRE(d_nodes2d_lay(&graph.all));
    D_TEST_EXPECT(d_internal_tests_scene2d_apart(&graph.all));
    D_TEST_EXPECT( (graph.nodes[CUBE].size.y == 34.0) &&
                   (graph.nodes[NOISE].size.x > graph.nodes[OUT].size.x) );

    for (uint32_t at = 0u; at < LINKS; ++at)
    {
        const struct dj_nodes2d_node* const one =
            &graph.nodes[graph.links[at].from];
        const struct dj_nodes2d_node* const two =
            &graph.nodes[graph.links[at].to];
        // filled before they are read
        struct dj_point2d                   from;
        struct dj_point2d                   to;

        d_nodes2d_ends(&graph.all,
                       at,
                       &from,
                       &to);
        D_TEST_EXPECT( (from.x == (one->at.x + one->size.x))  &&
                       (from.y == (one->at.y + 17.0))         &&
                       (to.x == two->at.x)                    &&
                       (to.y == (two->at.y + 17.0)) );
    }

    d_scene2d_init(&scene);
    d_nodes2d_draw(&graph.all,
                   &look,
                   &scene);
    D_TEST_REQUIRE(d_scene2d_finish(&scene));
    D_TEST_EXPECT( (d_scene2d_count(&scene,
                                    6u) == NODES)  &&
                   (d_scene2d_count(&scene,
                                    9u) == NODES)  &&
                   (d_scene2d_count(&scene,
                                    4u) == LINKS) );
    D_TEST_EXPECT( (d_scene2d_count(&scene,
                                    5u) == 0u)   &&
                   (d_scene2d_count(&scene,
                                    8u) == 0u)   &&
                   (d_scene2d_count(&scene,
                                    11u) == 0u)  &&
                   (d_scene2d_count(&scene,
                                    12u) == 0u) );
    d_scene2d_release(&scene);

    return true;
}

/*
d_tests_scene2d_nodes_canvas
  - a line every 25, every fifth of them stronger, counted from nought
  - as many however fine they are and however far out
  - a dot where two of them would cross
  - with nothing on it, it is its paper
*/
bool
d_tests_scene2d_nodes_canvas(void)
{
    const struct dj_nodes2d_look look =
        d_internal_tests_scene2d_look(0xFFFFFFu);

    for (uint32_t each = 0u; each < 6u; ++each)
    {
        static const double        STEPS[2] = { 25.0, 0.1 };
        const enum dj_nodes2d_grid grid     = (enum dj_nodes2d_grid)(each % 3u);
        const double               step     = STEPS[each / 3u];
        const double               far      =
            (each < 3u) ? 0.0 : (step * 5000000.0);
        const struct dj_rect2d     box      = d_rect2d_make((step * -2.2) + far,
                                                            (step * -2.2) + far,
                                                            step * 12.4,
                                                            step * 8.4);
        struct dj_scene2d          scene;  // filled before it is read

        d_scene2d_init(&scene);
        d_nodes2d_draw_canvas(&look,
                              grid,
                              step,
                              box,
                              40u,
                              &scene);
        D_TEST_REQUIRE(d_scene2d_finish(&scene));

        const struct dj_scene2d_item* const paper = d_scene2d_find(&scene,
                                                                   40u);

        D_TEST_REQUIRE(paper != NULL);
        D_TEST_EXPECT( (paper->hit)         &&
                       (paper->role == 1u)  &&
                       (paper->width == (box.x1 - box.x0)) );
        D_TEST_EXPECT(d_scene2d_count(&scene,
                                      2u) == ((grid == D_NODES2D_GRID_NONE)
                                              ? 0u
                                              : 2u));

        // -2 to 10 across and -2 to 6 down: 13 lines and 9, of which 3 and 2
        // are fifths
        if (grid == D_NODES2D_GRID_LINES)
        {
            D_TEST_EXPECT( (paper[1].count == (2u * (10u + 7u))) &&
                           (paper[2].count == (2u * (3u + 2u))) );
            D_TEST_EXPECT(d_color_rgba_u8_equal(paper[2].stroke.paint.color,
                                                look.paints.major.color));
        }
        else if (grid == D_NODES2D_GRID_DOTS)
        {
            D_TEST_EXPECT( (paper[1].count == (2u * (10u * 9u))) &&
                           (paper[2].count == (2u * (3u * 9u))) );
            D_TEST_EXPECT( (paper[1].stroke.cap == D_PATH2D_CAP_ROUND) &&
                           (paper[2].stroke.width > paper[1].stroke.width) );
        }

        d_scene2d_release(&scene);
    }

    return true;
}

/*
d_tests_scene2d_nodes_seen
  - a header has its colour, a swatch its own, and the canvas its paper beside
    them
  - the middle of a link has its colour, or the one between its two
*/
bool
d_tests_scene2d_nodes_seen(void)
{
    const struct dj_nodes2d_look           look =
        d_internal_tests_scene2d_look(0xFFFFFFu);
    // filled before they are read
    struct dj_internal_tests_scene2d_graph graph;
    struct dj_nodes2d_options              how;
    struct dj_scene2d                      scene;
    struct dj_surface2d                    page;

    d_nodes2d_options_init(&how);
    how.straight         = true;
    how.sizes.link_width = 6.0;
    d_internal_tests_scene2d_graph(&graph,
                                   &how);
    graph.links[4].paint = d_tests_scene2d_paint(0xFF0000u);
    graph.links[4].end   = d_tests_scene2d_paint(0x0000FFu);
    graph.links[1].paint = d_tests_scene2d_paint(0x00FF00u);
    D_TEST_REQUIRE(d_nodes2d_lay(&graph.all));

    const struct dj_rect2d box = d_rect2d_grow(graph.all.box,
                                               40.0);

    d_scene2d_init(&scene);
    d_scene2d_set_view(&scene,
                       box.x0,
                       box.y0,
                       box.x1 - box.x0,
                       box.y1 - box.y0);
    d_nodes2d_draw_canvas(&look,
                          D_NODES2D_GRID_NONE,
                          25.0,
                          d_scene2d_view(&scene),
                          0u,
                          &scene);
    d_nodes2d_draw(&graph.all,
                   &look,
                   &scene);
    D_TEST_REQUIRE( (d_scene2d_finish(&scene)) &&
                    (d_scene2d_to_surface(&scene,
                                          NULL,
                                          &page)) );

    for (uint32_t at = 0u; at < 5u; ++at)
    {
        const struct dj_nodes2d_node* const set    = &graph.nodes[SET];
        struct dj_point2d                   here =
            { box.x0 + 5.0, box.y0 + 5.0 };
        uint32_t                            wanted = 0xFFFFFFu;
        // filled before they are read
        struct dj_point2d                   from;
        struct dj_point2d                   to;

        d_nodes2d_ends(&graph.all,
                       (at == 1u) ? 1u : 4u,
                       &from,
                       &to);

        if ( (at == 1u) ||
             (at == 2u) )
        {
            here.x = (from.x + to.x) / 2.0;
            here.y = (from.y + to.y) / 2.0;
            wanted = (at == 1u) ? 0x00FF00u : 0x800080u;
        }
        else if (at == 3u)
        {
            here.x = (set->at.x + set->size.x) - 30.0;
            here.y = set->at.y + graph.rows[12].y + 11.0;
            wanted = 0xC08040u;
        }
        else if (at == 4u)
        {
            here.x = (set->at.x + set->size.x) - 30.0;
            here.y = set->at.y + 24.0;
            wanted = 0x1D725Eu;
        }

        const size_t                  x     = (size_t)floor(here.x - box.x0);
        const size_t                  y     = (size_t)floor(here.y - box.y0);
        const uint8_t* const          pixel =
            page.pixels + (y * page.stride) + (x * 4u);
        const struct dj_color_rgba_u8 seen  = d_color_rgba_u8_make(pixel[0],
                                                                   pixel[1],
                                                                   pixel[2],
                                                                   255u);

        D_TEST_EXPECT(d_color_rgba_u8_distance(
                          seen,
                          d_color_rgba_u8_from_rgb_hex(wanted)) < 4.0);
    }

    d_surface2d_release(&page);
    d_scene2d_release(&scene);

    return true;
}
