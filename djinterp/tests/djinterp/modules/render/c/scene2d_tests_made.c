/*******************************************************************************
* djinterp [render]                                         scene2d_tests_made.c
*
* The scenes' suite, block "made": a scene made, copied, read from its beginning
* to its end, and asked what is where.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/render/c/scene2d_tests_made.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "./scene2d_tests.h"  // corresponding header

// std
#include <math.h>     // fabs
#include <stdbool.h>  // bool
#include <stddef.h>   // NULL, size_t
#include <string.h>   // strcmp, strlen
// tested
#include "../../../../../inc/djinterp/modules/render/c/scene2d.h"  // d_scene2d_*


/**
 * @brief Whether two numbers are the same but for what is lost in working them
 *        out.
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
    return fabs(_a - _b) <= 1e-9;
}

/*
d_tests_scene2d_made_groups
  - an item knows the group it is in, and a group where what is in it ends
  - groups that were never ended are ended as the scene is finished
  - an item by its number is the same item however many were added after it
  - the names a program gives its items are its own numbers, and are counted and
    found
*/
bool
d_tests_scene2d_made_groups(void)
{
    struct dj_scene2d scene;  // filled before it is read

    d_scene2d_init(&scene);
    d_scene2d_set_view(&scene,
                       0.0,
                       0.0,
                       100.0,
                       50.0);

    const struct dj_scene2d_ref first = d_scene2d_ref_of(&scene,
                                                         d_scene2d_rect(&scene,
                                                                        1.0,
                                                                        2.0,
                                                                        3.0,
                                                                        4.0,
                                                                        0.0));
    const struct dj_scene2d_ref group = d_scene2d_ref_of(&scene,
                                                         d_scene2d_begin(&scene,
                                                                         7u,
                                                                         10.0,
                                                                         20.0));

    // enough for every row to move more than once
    for (uint32_t at = 0u; at < 3000u; ++at)
    {
        d_scene2d_circle(&scene,
                         (double)at,
                         0.0,
                         1.0)->role = 1u + (at % 3u);
    }

    d_scene2d_end(&scene);
    d_scene2d_begin(&scene,
                    8u,
                    0.0,
                    0.0);
    d_scene2d_rect(&scene,
                   0.0,
                   0.0,
                   1.0,
                   1.0,
                   0.0);
    D_TEST_EXPECT(d_scene2d_finish(&scene));
    D_TEST_EXPECT(d_scene2d_is_whole(&scene));
    D_TEST_EXPECT( (scene.item_count == 3005u) &&
                   (scene.items[0].end == 3005u) );
    D_TEST_EXPECT( (d_scene2d_ref_get(first)->width == 3.0) &&
                   (d_scene2d_ref_get(first)->parent == 0u) );
    D_TEST_EXPECT( (group.at == 2u) &&
                   (d_scene2d_ref_get(group)->ref == 7u) );
    D_TEST_EXPECT( (scene.items[2].end == 3003u)  &&
                   (scene.items[3].parent == 2u)  &&
                   (scene.items[3002].parent == 2u) );
    D_TEST_EXPECT( (scene.items[3003].end == 3005u) &&
                   (scene.items[3004].parent == 3003u) );
    D_TEST_EXPECT( (d_scene2d_count(&scene,
                                    1u) == 1000u) &&
                   (d_scene2d_count(&scene,
                                    9u) == 0u) );
    D_TEST_EXPECT(d_scene2d_find(&scene,
                                 8u) == &scene.items[3003]);
    D_TEST_EXPECT(d_scene2d_find(&scene,
                                 9u) == NULL);
    d_scene2d_release(&scene);
    D_TEST_EXPECT( (scene.items == NULL) &&
                   (scene.item_count == 0u) );

    return true;
}

/*
d_tests_scene2d_made_words
  - a title and a font are copied, and are empty texts where there are none
  - a text is copied, of whatever length
  - one within a width is cut at a character, with an ellipsis, and one that
    fits is whole
*/
bool
d_tests_scene2d_made_words(void)
{
    static const char* const LONGER  =
        "d\xC3\xA9j\xC3\xA0 vu, d\xC3\xA9j\xC3\xA0 vu";
    struct dj_scene2d        scene;  // filled before it is read
    char                     name[8] = "picture";

    d_scene2d_init(&scene);
    D_TEST_EXPECT( (strcmp(d_scene2d_title(&scene),
                           "") == 0) &&
                   (strcmp(d_scene2d_font(&scene),
                           "") == 0) );
    d_scene2d_set_title(&scene,
                        name,
                        4u);
    d_scene2d_set_font(&scene,
                       "serif",
                       5u);
    name[0] = 'x';
    d_scene2d_text(&scene,
                   0.0,
                   0.0,
                   "one two",
                   7u,
                   10.0,
                   400,
                   D_SCENE2D_ANCHOR_START);
    d_scene2d_text_within(&scene,
                          0.0,
                          0.0,
                          "one two",
                          7u,
                          10.0,
                          400,
                          D_SCENE2D_ANCHOR_START,
                          1000.0);
    d_scene2d_text_within(&scene,
                          0.0,
                          0.0,
                          LONGER,
                          strlen(LONGER),
                          10.0,
                          400,
                          D_SCENE2D_ANCHOR_START,
                          30.0);
    D_TEST_EXPECT(d_scene2d_finish(&scene));
    D_TEST_EXPECT( (strcmp(d_scene2d_title(&scene),
                           "pict") == 0) &&
                   (strcmp(d_scene2d_font(&scene),
                           "serif") == 0) );
    D_TEST_EXPECT( (strcmp(d_scene2d_text_of(&scene,
                                             &scene.items[1]),
                           "one two") == 0) &&
                   (scene.items[1].count == 7u) );
    D_TEST_EXPECT(strcmp(d_scene2d_text_of(&scene,
                                           &scene.items[2]),
                         "one two") == 0);

    const char* const cut  = d_scene2d_text_of(&scene,
                                               &scene.items[3]);
    const size_t      size = strlen(cut);

    D_TEST_EXPECT( (size > 3u)              &&
                   (size < strlen(LONGER))  &&
                   (strcmp(cut + size - 3u,
                           "\xE2\x80\xA6") == 0) );

    // not in the middle of a character
    D_TEST_EXPECT( ((unsigned char)cut[size - 4u] < 0x80u) ||
                   (((unsigned char)cut[size - 4u] & 0xC0u) == 0x80u) );
    D_TEST_EXPECT(d_scene2d_text_of(&scene,
                                    &scene.items[0])[0] == '\0');
    d_scene2d_release(&scene);

    return true;
}

/*
d_tests_scene2d_made_copy
  - a copy has every row, and a picture of its own with the same serial
  - what is done to one leaves the other alone
  - an emptied scene has nothing in it and is made again in the memory it had
  - a scene that is not finished has no boxes, so nothing is found at a place
*/
bool
d_tests_scene2d_made_copy(void)
{
    struct dj_scene2d scene;  // filled before they are read
    struct dj_scene2d copy;

    D_TEST_REQUIRE(d_tests_scene2d_every(&scene));

    const uint32_t                      count   = scene.item_count;
    const struct dj_scene2d_item* const items   = scene.items;
    const struct dj_scene2d_item* const picture = d_scene2d_find(&scene,
                                                                 105u);

    D_TEST_EXPECT( (picture) &&
                   (scene.pictures[picture->first].serial != 0u) );
    D_TEST_REQUIRE(d_scene2d_copy(&copy,
                                  &scene));
    D_TEST_EXPECT( (copy.item_count == count)   &&
                   (copy.items != scene.items)  &&
                   (copy.boxes != NULL) );
    D_TEST_EXPECT(copy.pictures[0].serial == scene.pictures[0].serial);
    D_TEST_EXPECT(copy.pictures[0].state != scene.pictures[0].state);
    d_scene2d_clear(&scene);
    D_TEST_EXPECT( (scene.item_count == 0u)  &&
                   (scene.items == items)    &&
                   (scene.title == 0u) );
    D_TEST_EXPECT( (d_scene2d_find(&copy,
                                   104u) != NULL) &&
                   (strcmp(d_scene2d_text_of(&copy,
                                             d_scene2d_find(&copy,
                                                            104u)),
                           "R&D <3") == 0) );
    D_TEST_EXPECT(strcmp(d_scene2d_title(&copy),
                         "every paint") == 0);
    d_scene2d_rect(&scene,
                   0.0,
                   0.0,
                   9.0,
                   9.0,
                   0.0)->hit = true;
    D_TEST_EXPECT(d_scene2d_hit(&scene,
                                5.0,
                                5.0) == NULL);
    scene.items[1].ref = 3u;
    D_TEST_EXPECT(d_scene2d_finish(&scene));
    D_TEST_EXPECT(d_scene2d_hit(&scene,
                                5.0,
                                5.0) == &scene.items[1]);
    d_scene2d_release(&copy);
    d_scene2d_release(&scene);

    return true;
}

/*
d_tests_scene2d_made_walk
  - a group is come to before what is in it and after
  - an item's place is what all its groups do to it, and its opacity theirs
    together with a group's own
  - a group may be passed over
  - what the groups about an item do is the same asked of the item alone
*/
bool
d_tests_scene2d_made_walk(void)
{
    struct dj_scene2d      scene;  // filled before they are read
    struct dj_scene2d_walk walk;
    char                   order[32] = "";
    size_t                 size      = 0u;

    d_scene2d_init(&scene);
    d_scene2d_set_view(&scene,
                       0.0,
                       0.0,
                       200.0,
                       100.0);
    d_scene2d_rect(&scene,
                   0.0,
                   0.0,
                   20.0,
                   10.0,
                   0.0)->ref = 1u;
    d_scene2d_begin(&scene,
                    2u,
                    50.0,
                    20.0)->opacity       = 0.5;
    d_scene2d_circle(&scene,
                     5.0,
                     5.0,
                     5.0)->ref           = 3u;

    struct dj_scene2d_item* const inner = d_scene2d_begin(&scene,
                                                          4u,
                                                          10.0,
                                                          0.0);

    inner->opacity = 0.5;
    d_scene2d_transform(&scene,
                        inner,
                        d_affine2d_make_scale(2.0,
                                              2.0));
    d_scene2d_text(&scene,
                   1.0,
                   1.0,
                   "word",
                   4u,
                   10.0,
                   400,
                   D_SCENE2D_ANCHOR_START)->ref = 5u;
    d_scene2d_end(&scene);
    d_scene2d_end(&scene);
    d_scene2d_line(&scene,
                   0.0,
                   0.0,
                   5.0,
                   5.0)->ref = 6u;
    D_TEST_EXPECT(d_scene2d_finish(&scene));
    d_scene2d_walk_begin(&walk,
                         &scene,
                         d_affine2d_make_translate(100.0,
                                                   0.0));

    while (d_scene2d_walk_next(&walk))
    {
        order[size]      =
            (char)((walk.leaves ? 'a' : '0') + (char)walk.item->ref);
        order[size + 1u] = '\0';
        ++size;

        if (walk.item->ref == 5u)
        {
            const struct dj_point2d  at   = d_affine2d_apply(&walk.by,
                                                             1.0,
                                                             1.0);
            const struct dj_affine2d own  = d_scene2d_space_of(&scene,
                                                               walk.item);
            const struct dj_point2d  here = d_affine2d_apply(&own,
                                                             1.0,
                                                             1.0);

            D_TEST_EXPECT(d_internal_tests_scene2d_near(walk.opacity,
                                                        0.25));
            D_TEST_EXPECT( (d_internal_tests_scene2d_near(at.x,
                                                          162.0)) &&
                           (d_internal_tests_scene2d_near(at.y,
                                                          22.0)) );
            D_TEST_EXPECT( (d_internal_tests_scene2d_near(here.x,
                                                          62.0)) &&
                           (d_internal_tests_scene2d_near(here.y,
                                                          22.0)) );
        }
    }

    D_TEST_EXPECT(strcmp(order,
                         "12345ec6") == 0);
    size = 0u;
    d_scene2d_walk_begin(&walk,
                         &scene,
                         d_affine2d_make_translate(0.0,
                                                   0.0));

    while (d_scene2d_walk_next(&walk))
    {
        size += 1u;

        if ( (walk.item->shape == D_SCENE2D_SHAPE_GROUP) &&
             (!walk.leaves) )
        {
            d_scene2d_walk_skip(&walk);
        }
    }

    // a box, a group and its end, a line
    D_TEST_EXPECT(size == 4u);
    d_scene2d_release(&scene);

    return true;
}

/*
d_tests_scene2d_made_hit
  - what is over another is found before it, and what cannot be picked is as if
    it were not there
  - a circle is not its box, and a line has the width it is drawn at
  - what a group is held to hides what is past it
*/
bool
d_tests_scene2d_made_hit(void)
{
    struct dj_scene2d scene;  // filled before it is read

    d_scene2d_init(&scene);
    d_scene2d_set_view(&scene,
                       0.0,
                       0.0,
                       200.0,
                       200.0);

    struct dj_scene2d_item* item = d_scene2d_rect(&scene,
                                                  0.0,
                                                  0.0,
                                                  100.0,
                                                  100.0,
                                                  0.0);

    item->fill = d_tests_scene2d_paint(0x010101u);
    item->ref  = 1u;
    item->hit  = true;
    item       = d_scene2d_circle(&scene,
                                  50.0,
                                  50.0,
                                  20.0);
    item->fill = d_tests_scene2d_paint(0x020202u);
    item->ref  = 2u;
    item->hit  = true;
    item       = d_scene2d_rect(&scene,
                                0.0,
                                0.0,
                                200.0,
                                200.0,
                                0.0);
    item->fill = d_tests_scene2d_paint(0x030303u);
    item->ref  = 3u;
    d_scene2d_clip(d_scene2d_begin(&scene,
                                   0u,
                                   120.0,
                                   0.0),
                   20.0,
                   20.0,
                   0.0);
    item       = d_scene2d_rect(&scene,
                                0.0,
                                0.0,
                                60.0,
                                60.0,
                                0.0);
    item->fill = d_tests_scene2d_paint(0x040404u);
    item->ref  = 4u;
    item->hit  = true;
    d_scene2d_end(&scene);
    item         = d_scene2d_line(&scene,
                                  0.0,
                                  150.0,
                                  100.0,
                                  150.0);
    item->stroke = d_scene2d_stroke_of(d_tests_scene2d_paint(0x050505u),
                                       2.0);
    item->ref    = 5u;
    item->hit    = true;
    D_TEST_EXPECT(d_scene2d_finish(&scene));

    static const double   PLACES[7][2] =
        { { 50.0, 50.0 }, { 10.0, 10.0 }, { 33.0, 33.0 }, { 130.0, 10.0 },
          { 150.0, 10.0 }, { 50.0, 150.5 }, { 190.0, 190.0 } };
    static const uint32_t UNDER[7]     = { 2u, 1u, 1u, 4u, 0u, 5u, 0u };

    for (uint32_t at = 0u; at < 7u; ++at)
    {
        const struct dj_scene2d_item* const top = d_scene2d_hit(&scene,
                                                                PLACES[at][0],
                                                                PLACES[at][1]);

        D_TEST_EXPECT(((top) ? top->ref : 0u) == UNDER[at]);
    }

    d_scene2d_release(&scene);

    return true;
}

/*
d_tests_scene2d_made_box
  - a scene's box is that of all in it, turned and stretched as it is
  - nothing has no box
  - an outline of a box is the box, with its corners, and of a text the box its
    letters are in
*/
bool
d_tests_scene2d_made_box(void)
{
    struct dj_scene2d scene;  // filled before they are read
    struct dj_path2d  outline;

    d_scene2d_init(&scene);
    D_TEST_EXPECT(d_scene2d_finish(&scene));
    D_TEST_EXPECT(d_rect2d_is_none(d_scene2d_bounds(&scene)));
    d_scene2d_clear(&scene);
    d_scene2d_rect(&scene,
                   -30.0,
                   5.0,
                   10.0,
                   10.0,
                   0.0)->fill = d_tests_scene2d_paint(0x010101u);
    d_scene2d_transform(&scene,
                        d_scene2d_begin(&scene,
                                        0u,
                                        100.0,
                                        100.0),
                        d_affine2d_make_scale(-2.0,
                                              3.0));
    d_scene2d_rect(&scene,
                   0.0,
                   0.0,
                   10.0,
                   10.0,
                   2.0)->fill = d_tests_scene2d_paint(0x010101u);
    d_scene2d_text(&scene,
                   5.0,
                   8.0,
                   "in",
                   2u,
                   1.0,
                   400,
                   D_SCENE2D_ANCHOR_MIDDLE);
    D_TEST_EXPECT(d_scene2d_finish(&scene));

    const struct dj_rect2d all = d_scene2d_bounds(&scene);

    D_TEST_EXPECT( (d_internal_tests_scene2d_near(all.x0,
                                                  -30.0)) &&
                   (d_internal_tests_scene2d_near(all.y0,
                                                  5.0)) );
    D_TEST_EXPECT( (d_internal_tests_scene2d_near(all.x1,
                                                  100.0)) &&
                   (d_internal_tests_scene2d_near(all.y1,
                                                  130.0)) );
    d_path2d_init(&outline);
    d_scene2d_outline(&scene,
                      &scene.items[3],
                      &outline);

    struct dj_rect2d box = d_path2d_bounds(&outline);

    D_TEST_EXPECT( (d_internal_tests_scene2d_near(box.x0,
                                                  0.0)) &&
                   (d_internal_tests_scene2d_near(box.x1,
                                                  10.0)) );
    D_TEST_EXPECT(!d_path2d_contains(&outline,
                                     0.2,
                                     0.2,
                                     D_PATH2D_NONZERO,
                                     0.01));
    D_TEST_EXPECT(d_path2d_contains(&outline,
                                    1.0,
                                    1.0,
                                    D_PATH2D_NONZERO,
                                    0.01));
    d_path2d_clear(&outline);
    d_scene2d_outline(&scene,
                      &scene.items[4],
                      &outline);
    box = d_path2d_bounds(&outline);
    D_TEST_EXPECT( (box.x0 < 5.0)  &&
                   (box.x1 > 5.0)  &&
                   (box.y0 < 8.0) );
    d_path2d_release(&outline);
    d_scene2d_release(&scene);

    return true;
}
