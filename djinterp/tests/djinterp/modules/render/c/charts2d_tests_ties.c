/*******************************************************************************
* djinterp [render]                                        charts2d_tests_ties.c
*
* The charts' suite, block "ties": things in a row with the lines between them
* as arcs (arcs2d.h), and as a table (matrix2d.h).
*
*
* requires:  C17
* path:      /tests/djinterp/modules/render/c/charts2d_tests_ties.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "./charts2d_tests.h"  // corresponding header

// std
#include <math.h>     // fabs
#include <stdbool.h>  // bool
#include <stddef.h>   // NULL
// tested
#include "../../../../../inc/djinterp/modules/render/c/arcs2d.h"  // d_arcs2d_*
#include "../../../../../inc/djinterp/modules/render/c/diagram2d.h"  // d_diagram2d_*
#include "../../../../../inc/djinterp/modules/render/c/matrix2d.h"  // d_matrix2d_*
#include "../../../../../inc/djinterp/modules/render/c/path2d.h"  // d_path2d_*
#include "../../../../../inc/djinterp/modules/render/c/scene2d.h"  // d_scene2d_*


// THINGS, TIES
//   constants: how many things the row below has, and how many lines.
#define THINGS 5u
#define TIES   4u

/**
 * @brief Five things, and four lines between them: from the first to the last,
 *        from the third back to the second, from the fourth to itself, and to
 *        the next.
 *
 * @param[out] _nodes  the things.
 * @param[out] _links  the lines.
 */
static
void
d_internal_tests_charts2d_row(
    struct dj_diagram2d_node _nodes[THINGS],
    struct dj_diagram2d_link _links[TIES]
)
{
    static const char* const NAMES[THINGS] =
        { "read", "parse", "check", "lower", "write" };
    static const uint32_t    ENDS[TIES][2] =
        { { 0u, 4u }, { 2u, 1u }, { 3u, 3u }, { 3u, 4u } };
    const struct dj_look2d   look          = d_tests_charts2d_look();

    for (uint32_t at = 0u; at < THINGS; ++at)
    {
        _nodes[at]        = d_diagram2d_node_of(NAMES[at],
                                                d_scene2d_paint_none());
        _nodes[at].weight = (double)(at * at);
        _nodes[at].ref    = 401u + at;
    }

    for (uint32_t at = 0u; at < TIES; ++at)
    {
        _links[at]     = d_diagram2d_link_of(ENDS[at][0],
                                             ENDS[at][1],
                                             d_scene2d_stroke_round(look.quiet,
                                                                    1.5));
        _links[at].ref = 451u + at;
    }

    return;
}

/**
 * @brief What the cell of a row and a column is called: the row in hundreds,
 *        and the column.
 *
 * @param[in] _state   what the first is called.
 * @param[in] _row     the row.
 * @param[in] _column  the column.
 * @return it.
 */
static
uint32_t
d_internal_tests_charts2d_cell(
    const void* _state,
    uint32_t    _row,
    uint32_t    _column
)
{
    return *(const uint32_t*)_state + (_row * 100u) + _column;
}

/**
 * @brief Whether all of a scene is in a box, but for a unit.
 *
 * @param[in,out] _scene  the scene, measured.
 * @param[in]     _box    the box.
 * @return true if so.
 */
static
bool
d_internal_tests_charts2d_holds(
    struct dj_scene2d* _scene,
    struct dj_rect2d   _box
)
{
    const bool             whole = d_scene2d_finish(_scene);
    const struct dj_rect2d all   = d_scene2d_bounds(_scene);

    return ( (whole)                      &&
             (all.x0 >= (_box.x0 - 1.0))  &&
             (all.y0 >= (_box.y0 - 1.0))  &&
             (all.x1 <= (_box.x1 + 1.0))  &&
             (all.y1 <= (_box.y1 + 1.0)) );
}

/*
d_tests_charts2d_ties_arcs
  - a thing is at its place, each as far from the next
  - an arc begins and ends at its two things, and reaches half as far as they
    are apart
  - a line from a thing to itself is no arc
  - all of it is in the box the row says
  - a thing that is heavier has a larger dot
*/
bool
d_tests_charts2d_ties_arcs(void)
{
    static const uint32_t  ORDER[THINGS] = { 4u, 2u, 0u, 1u, 3u };
    const struct dj_look2d look          = d_tests_charts2d_look();

    for (uint32_t each = 0u; each < 8u; ++each)
    {
        const bool               across = ((each & 1u) != 0u);
        const uint32_t* const    order  = ((each & 4u) != 0u) ? ORDER : NULL;
        struct dj_arcs2d_options how;  // filled before they are read
        struct dj_diagram2d_node nodes[THINGS];
        struct dj_diagram2d_link links[TIES];
        struct dj_arcs2d         row;
        struct dj_scene2d        scene;

        d_arcs2d_options_init(&how);
        D_TEST_EXPECT( (!how.across) &&
                       (!how.arrows) );
        how.across = across;
        how.arrows = ((each & 2u) != 0u);
        d_internal_tests_charts2d_row(nodes,
                                      links);
        d_scene2d_init(&scene);
        D_TEST_REQUIRE(d_arcs2d_lay(&row,
                                    nodes,
                                    THINGS,
                                    links,
                                    TIES,
                                    order,
                                    &look,
                                    &how));

        for (uint32_t place = 0u; place < THINGS; ++place)
        {
            const struct dj_diagram2d_node* node  = &nodes[row.order[place]];
            const double                    along =
                (across) ? node->at.x : node->at.y;

            D_TEST_EXPECT( (row.places[row.order[place]] == place) &&
                           (row.order[place] == ((order)
                                                 ? ORDER[place]
                                                 : place)) );
            D_TEST_EXPECT(d_tests_charts2d_near(along,
                                                row.step * (double)place));
        }

        D_TEST_EXPECT( (nodes[4].half.x > nodes[1].half.x) &&
                       (row.step >= ((nodes[4].half.x * 2.0) + 4.0)) );
        d_arcs2d_draw(&row,
                      &look,
                      &scene);
        D_TEST_EXPECT(d_internal_tests_charts2d_holds(&scene,
                                                      row.box));
        D_TEST_EXPECT(d_scene2d_count(&scene,
                                      D_TESTS_CHARTS2D_ROLE_LINK) ==
                      (TIES - 1u));
        D_TEST_EXPECT(d_scene2d_count(&scene,
                                      D_TESTS_CHARTS2D_ROLE_NODE) == THINGS);
        D_TEST_EXPECT(d_scene2d_find(&scene,
                                     453u) == NULL);

        const struct dj_scene2d_item* arc = d_scene2d_find(&scene,
                                                           451u);

        D_TEST_REQUIRE(arc != NULL);
        D_TEST_REQUIRE(arc->shape == D_SCENE2D_SHAPE_PATH);

        const struct dj_path2d path  = d_scene2d_path_of(&scene,
                                                         arc);
        const struct dj_rect2d box   = d_path2d_bounds(&path);
        const double           far   =
            fabs((double)row.places[4] - (double)row.places[0]) * row.step;
        const double           reach =
            (across) ? (box.y1 - box.y0) : (box.x1 - box.x0);
        const double           wide  =
            (across) ? (box.x1 - box.x0) : (box.y1 - box.y0);

        // one end is nearer to the row than the other, by how large their dots
        // are
        D_TEST_EXPECT( (reach >= ((far / 2.0) - 1e-6)) &&
                       (reach <= ((far / 2.0) + 8.0)) );
        D_TEST_EXPECT( (wide >= (far - 1e-6)) &&
                       (wide <= (far + 8.0)) );
        d_scene2d_release(&scene);
        d_arcs2d_release(&row);
        D_TEST_EXPECT( (row.places == NULL) &&
                       (row.order == NULL) );
    }

    return true;
}

/*
d_tests_charts2d_ties_matrix
  - ties between the same two add up
  - where what goes one way goes the other too, both cells have it
  - there is a cell for each tie, called what the program says, and a pointer
    finds it
  - groups stand apart where that is asked for
  - all of it is in the box the table says
*/
bool
d_tests_charts2d_ties_matrix(void)
{
    static const struct dj_matrix2d_tie TIED[5] =
        { { 0u, 1u, 2.0 }, { 0u, 1u, 0.5 }, { 1u, 0u, 1.0 }, { 2u, 3u, 4.0 },
          { 3u, 3u, 1.0 } };
    static const uint32_t               FIRST   = 7000u;
    const struct dj_look2d              look    = d_tests_charts2d_look();
    struct dj_matrix2d_thing            things[4];

    things[0] = d_matrix2d_thing_of("read",
                                    1u,
                                    d_look2d_series(&look,
                                                    0u));
    things[1] = d_matrix2d_thing_of("parse",
                                    1u,
                                    d_look2d_series(&look,
                                                    0u));
    things[2] = d_matrix2d_thing_of("check",
                                    2u,
                                    d_look2d_series(&look,
                                                    1u));
    things[3] = d_matrix2d_thing_of("write",
                                    2u,
                                    d_look2d_series(&look,
                                                    1u));

    for (uint32_t each = 0u; each < 4u; ++each)
    {
        struct dj_matrix2d_options how;  // filled before they are read
        struct dj_matrix2d         table;
        struct dj_scene2d          scene;

        d_matrix2d_options_init(&how);
        how.symmetric = ((each & 1u) != 0u);
        how.grouped   = ((each & 2u) != 0u);
        how.words     = D_CHART2D_WORDS_ALL;
        how.ref       = &d_internal_tests_charts2d_cell;
        how.state     = &FIRST;
        d_scene2d_init(&scene);
        D_TEST_REQUIRE(d_matrix2d_lay(&table,
                                      things,
                                      4u,
                                      TIED,
                                      5u,
                                      &look,
                                      &how));
        D_TEST_EXPECT( (table.weighted)  &&
                       (table.several)   &&
                       (table.most == 4.0) );
        D_TEST_EXPECT(d_matrix2d_weight(&table,
                                        0u,
                                        1u) == ((how.symmetric) ? 3.5 : 2.5));
        D_TEST_EXPECT(d_matrix2d_weight(&table,
                                        1u,
                                        0u) == ((how.symmetric) ? 3.5 : 1.0));
        D_TEST_EXPECT((d_matrix2d_weight(&table,
                                         3u,
                                         2u) >= 0.0) == how.symmetric);
        D_TEST_EXPECT( (d_matrix2d_weight(&table,
                                          3u,
                                          3u) == 1.0) &&
                       (d_matrix2d_weight(&table,
                                          0u,
                                          0u) < 0.0) );

        const double within  = table.starts[1] - table.starts[0];
        const double between = table.starts[2] - table.starts[1];

        D_TEST_EXPECT( (within == table.size) &&
                       ((between > within) == how.grouped) );
        d_matrix2d_draw(&table,
                        &look,
                        &scene);
        D_TEST_EXPECT(d_internal_tests_charts2d_holds(&scene,
                                                      table.box));
        D_TEST_EXPECT(d_scene2d_count(&scene,
                                      D_TESTS_CHARTS2D_ROLE_MARK) ==
                      ((how.symmetric) ? 5u : 4u));
        D_TEST_EXPECT( (d_tests_charts2d_says(&scene,
                                              "4")) &&
                       (d_tests_charts2d_says(&scene,
                                              (how.symmetric)
                                              ? "3.5"
                                              : "2.5")) );

        const struct dj_scene2d_item* found = d_scene2d_hit(&scene,
                                                            d_matrix2d_middle(
                                                                &table,
                                                                3u),
                                                            d_matrix2d_middle(
                                                                &table,
                                                                2u));

        D_TEST_REQUIRE(found != NULL);
        D_TEST_EXPECT(found->ref == 7203u);
        D_TEST_EXPECT(d_scene2d_hit(&scene,
                                    d_matrix2d_middle(&table,
                                                      0u),
                                    d_matrix2d_middle(&table,
                                                      0u)) == NULL);
        d_scene2d_release(&scene);
        d_matrix2d_release(&table);
    }

    return true;
}

/*
d_tests_charts2d_ties_large
  - nothing has no cell and no place
  - ties that do not say how much are one each
  - of many things the cells are small, and there are no names
  - a table of too many is empty, and not refused
*/
bool
d_tests_charts2d_ties_large(void)
{
    static const struct dj_matrix2d_tie NONE[2] =
        { { 0u, 1u, 0.0 }, { 0u, 1u, 0.0 } };
    const struct dj_look2d              look    = d_tests_charts2d_look();
    struct dj_matrix2d_thing            things[100];
    struct dj_matrix2d                  table;  // filled before they are read
    struct dj_arcs2d                    row;
    struct dj_scene2d                   scene;

    for (uint32_t at = 0u; at < 100u; ++at)
    {
        things[at] = d_matrix2d_thing_of("a thing",
                                         0u,
                                         look.ink);
    }

    d_scene2d_init(&scene);
    D_TEST_REQUIRE(d_arcs2d_lay(&row,
                                NULL,
                                0u,
                                NULL,
                                0u,
                                NULL,
                                &look,
                                NULL));
    d_arcs2d_draw(&row,
                  &look,
                  &scene);
    D_TEST_EXPECT( (row.box.x1 > row.box.x0) &&
                   (row.box.y1 > row.box.y0) );
    d_arcs2d_release(&row);
    D_TEST_REQUIRE(d_matrix2d_lay(&table,
                                  NULL,
                                  0u,
                                  NULL,
                                  0u,
                                  &look,
                                  NULL));
    d_matrix2d_draw(&table,
                    &look,
                    &scene);
    D_TEST_EXPECT( (table.count == 0u) &&
                   (d_scene2d_count(&scene,
                                    D_TESTS_CHARTS2D_ROLE_MARK) == 0u) );
    d_matrix2d_release(&table);
    D_TEST_REQUIRE(d_matrix2d_lay(&table,
                                  things,
                                  100u,
                                  NONE,
                                  2u,
                                  &look,
                                  NULL));
    D_TEST_EXPECT( (!table.weighted) &&
                   (d_matrix2d_weight(&table,
                                      0u,
                                      1u) == 2.0) );
    D_TEST_EXPECT( (table.text == 0.0)   &&
                   (table.names == 0.0)  &&
                   (table.size < 14.0) );
    d_matrix2d_draw(&table,
                    &look,
                    &scene);
    D_TEST_EXPECT(d_scene2d_count(&scene,
                                  D_TESTS_CHARTS2D_ROLE_MARK) == 1u);
    D_TEST_EXPECT(d_scene2d_count(&scene,
                                  D_TESTS_CHARTS2D_ROLE_LABEL) == 0u);
    d_matrix2d_release(&table);
    D_TEST_REQUIRE(d_matrix2d_lay(&table,
                                  things,
                                  D_MATRIX2D_MOST,
                                  NONE,
                                  2u,
                                  &look,
                                  NULL));
    D_TEST_EXPECT(table.count == 0u);
    d_matrix2d_release(&table);
    d_matrix2d_release(&table);
    d_scene2d_release(&scene);

    return true;
}
