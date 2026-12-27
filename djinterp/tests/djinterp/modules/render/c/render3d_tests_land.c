/*******************************************************************************
* djinterp [render]                                        render3d_tests_land.c
*
* The 3D suite, block "land": landscapes of numbers, and the axes about a space.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/render/c/render3d_tests_land.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "./render3d_tests.h"  // corresponding header

// std
#include <math.h>     // NAN, fabs
#include <stdbool.h>  // bool
#include <stddef.h>   // NULL
#include <string.h>   // strcmp
// tested
#include "../../../../../inc/djinterp/modules/render/c/axes3d.h"  // dj_axis3d
#include "../../../../../inc/djinterp/modules/render/c/heights3d.h"  // dj_heights3d
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // int64_t, uint32_t


/*
d_tests_render3d_land_heights
  - the numbers are as they were given, and the box is by how many there are
  - a number is as high as the scale has it, and rows go toward the reader or
    away from it
  - a face has four numbers about it: one that is missing has none
  - a shade is how high a point is among them
*/
bool
d_tests_render3d_land_heights(void)
{
    double              numbers[20];  // filled before they are read
    struct dj_heights3d land;
    struct dj_mesh3d    mesh;

    for (uint32_t at = 0u; at < 20u; ++at)
    {
        numbers[at] = (double)(at * 5u);
    }

    land = d_heights3d_of(numbers,
                          5u,
                          4u);
    D_TEST_EXPECT( (land.least == 0.0)  &&
                   (land.most == 95.0)  &&
                   (land.whole) );
    D_TEST_EXPECT( (land.scale.from == 0.0)  &&
                   (land.scale.to == 100.0)  &&
                   (d_heights3d_at(&land,
                                   2u,
                                   1u) == 35.0) );
    D_TEST_EXPECT(fabs((land.high.x - land.low.x) - 2.0) < 1e-12);

    struct dj_vec3d place = d_heights3d_place(&land,
                                              4u,
                                              0u,
                                              100.0);

    D_TEST_EXPECT( (fabs(place.x - land.high.x) < 1e-12)  &&
                   (fabs(place.y - land.high.y) < 1e-12)  &&
                   (fabs(place.z - land.low.z) < 1e-12) );
    land.behind = true;
    place       = d_heights3d_place(&land,
                                    0u,
                                    0u,
                                    0.0);
    D_TEST_EXPECT( (fabs(place.x - land.low.x) < 1e-12)  &&
                   (fabs(place.y - land.low.y) < 1e-12)  &&
                   (fabs(place.z - land.high.z) < 1e-12) );
    d_mesh3d_init(&mesh);
    D_TEST_EXPECT(d_heights3d_add_faces(&land,
                                        &mesh));
    D_TEST_EXPECT( (mesh.point_count == 20u)  &&
                   (mesh.face_count == 24u)   &&
                   (mesh.shades != NULL) );
    D_TEST_EXPECT( (mesh.shades[0] < 0.01f)   &&
                   (mesh.shades[19] > 0.99f)  &&
                   (mesh.shades[7] > mesh.shades[6]) );
    d_mesh3d_release(&mesh);

    // the four faces about a number that is missing are not there
    numbers[6] = NAN;
    land       = d_heights3d_of(numbers,
                                5u,
                                4u);
    D_TEST_EXPECT( (land.most == 95.0) &&
                   (land.whole) );
    D_TEST_EXPECT(d_heights3d_add_faces(&land,
                                        &mesh));
    D_TEST_EXPECT(mesh.face_count == 16u);
    d_mesh3d_release(&mesh);
    D_TEST_EXPECT(d_heights3d_add_lines(&land,
                                        0.01,
                                        &mesh));
    D_TEST_EXPECT( (mesh.face_count > 100u) &&
                   (d_mesh3d_is_sound(&mesh)) );
    d_mesh3d_release(&mesh);

    // none at all
    for (uint32_t at = 0u; at < 20u; ++at)
    {
        numbers[at] = NAN;
    }

    land = d_heights3d_of(numbers,
                          5u,
                          4u);
    D_TEST_EXPECT( (land.least > land.most)  &&
                   (land.scale.from == 0.0)  &&
                   (land.scale.to == 1.0) );

    return true;
}

/**
 * @brief Writes the name of a day, for an axis that asks for them.
 *
 * @param[in]  _state  nothing.
 * @param[in]  _at     which day, from 0.
 * @param[out] _room   its name.
 * @return it.
 */
static
const char*
d_internal_tests_render3d_day(
    const void* _state,
    uint32_t    _at,
    char        _room[D_NUMBER_TEXT_MAX]
)
{
    const struct dj_number_text how = d_number_text_plain();

    (void)_state;
    (void)d_number_text_write_integer(&how,
                                      (int64_t)_at + 1,
                                      _room);

    return _room;
}

/*
d_tests_render3d_land_axes
  - numbers are from the beginning of the scale to its end, and names one to
    each place
  - a name is one there is, or one that is written when it is asked for
  - floor and walls are behind the space, and the words in no other's way
*/
bool
d_tests_render3d_land_axes(void)
{
    static const char* const      MONTHS[4] = { "Jan", "Feb", "Mar", "Apr" };
    struct dj_axis3d              axes[3];  // filled before they are read
    char                          room[D_NUMBER_TEXT_MAX];
    struct dj_scene2d             scene;
    struct dj_labels2d            labels;
    struct dj_mesh3d              mesh;
    struct dj_stage3d*            stage     = d_stage3d_new(NULL);
    struct dj_stage3d_eye         eye       = d_stage3d_eye_plain();
    const struct dj_color_rgba_u8 white     =
        d_color_rgba_u8_from_rgb_hex(0xFFFFFFu);
    const struct dj_palette2d     palette   = d_palette2d_of_paper(white);
    struct dj_look2d              look      = d_look2d_of(&palette);
    const struct dj_vec3d         low       = d_vec3d_make(-1.0,
                                                           0.0,
                                                           -1.0);
    const struct dj_vec3d         high      = d_vec3d_make(1.0,
                                                           1.0,
                                                           1.0);
    const struct dj_point2d       corner    = { 0.0, 0.0 };

    axes[0]         = d_axis3d_names(MONTHS,
                                     4u);
    axes[1]         = d_axis3d_numbers(d_scale2d_linear(0.0,
                                                        100.0,
                                                        5u,
                                                        true));
    axes[2]         = d_axis3d_names(MONTHS,
                                     4u);
    axes[2].name    = &d_internal_tests_render3d_day;
    axes[1].label   = "Height";
    look.roles.tick = 7u;
    D_TEST_EXPECT( (d_axis3d_count(&axes[0]) == 4u) &&
                   (d_axis3d_count(&axes[1]) == 6u) );
    D_TEST_EXPECT( (d_axis3d_place(&axes[0],
                                   0u) == 0.0) &&
                   (d_axis3d_place(&axes[0],
                                   3u) == 1.0) );
    D_TEST_EXPECT(fabs(d_axis3d_place(&axes[1],
                                      1u) - 0.2) < 1e-12);
    D_TEST_EXPECT( (strcmp(d_axis3d_text(&axes[0],
                                         1u,
                                         room),
                           "Feb") == 0) &&
                   (strcmp(d_axis3d_text(&axes[1],
                                         1u,
                                         room),
                           "20") == 0) );
    D_TEST_EXPECT(strcmp(d_axis3d_text(&axes[2],
                                       2u,
                                       room),
                         "3") == 0);
    D_TEST_REQUIRE(stage != NULL);
    d_mesh3d_init(&mesh);
    D_TEST_REQUIRE(d_mesh3d_add_box(&mesh,
                                    d_vec3d_make(0.5,
                                                 0.5,
                                                 0.5)));
    D_TEST_REQUIRE(d_stage3d_add(stage,
                                 &mesh,
                                 d_stage3d_surface_of(white),
                                 false));
    eye.edge = 50.0;
    d_stage3d_look(stage,
                   low,
                   high,
                   &eye,
                   500.0,
                   380.0,
                   white,
                   look.palette.ink);
    d_scene2d_init(&scene);
    d_scene2d_set_view(&scene,
                       0.0,
                       0.0,
                       500.0,
                       380.0);
    d_labels2d_init(&labels,
                    d_scene2d_view(&scene));
    d_axes3d_draw(axes,
                  &look,
                  stage,
                  corner,
                  low,
                  high,
                  &labels,
                  &scene);
    D_TEST_EXPECT( (d_scene2d_finish(&scene)) &&
                   (!labels.lost) );
    D_TEST_EXPECT( (d_scene2d_count(&scene,
                                    7u) >= 10u) &&
                   (labels.count >= 10u) );

    bool clear = true;

    for (uint32_t at = 0u; at < labels.count; ++at)
    {
        for (uint32_t other = 0u; other < at; ++other)
        {
            clear = ( (clear) &&
                      (!d_rect2d_overlap(labels.taken[at],
                                         labels.taken[other])) );
        }
    }

    D_TEST_EXPECT(clear);
    d_labels2d_release(&labels);
    d_scene2d_release(&scene);
    d_stage3d_free(stage);

    return true;
}
