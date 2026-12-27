/*******************************************************************************
* djinterp [render]                                        render3d_tests_mesh.c
*
* The 3D suite, block "mesh": points in space, the solids there are, and meshes
* put together.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/render/c/render3d_tests_mesh.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "./render3d_tests.h"  // corresponding header

// std
#include <math.h>     // HUGE_VAL, NAN, fabs, sin
#include <stdbool.h>  // bool
#include <stddef.h>   // NULL, size_t
// tested
#include "../../../../../inc/djinterp/modules/render/c/mesh3d.h"  // dj_mesh3d
#include "../../../../../inc/djinterp/modules/render/c/vec3d.h"  // dj_vec3d
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t


/**
 * @brief Whether every face looks to where the normals of its corners do.
 *
 * @param[in] _mesh  the mesh.
 * @return true if so.
 */
static
bool
d_internal_tests_render3d_looks_out(
    const struct dj_mesh3d* _mesh
)
{
    bool out = true;

    for (size_t at = 0u; at < _mesh->face_count; ++at)
    {
        const uint32_t* const face  = &_mesh->faces[at * 3u];
        const struct dj_vec3d from  = d_mesh3d_at(_mesh,
                                                  face[0]);
        const struct dj_vec3d a     = d_vec3d_sub(d_mesh3d_at(_mesh,
                                                              face[1]),
                                                  from);
        const struct dj_vec3d b     = d_vec3d_sub(d_mesh3d_at(_mesh,
                                                              face[2]),
                                                  from);
        const struct dj_vec3d looks = d_vec3d_cross(a,
                                                    b);
        struct dj_vec3d       way   = d_vec3d_make(0.0,
                                                   0.0,
                                                   0.0);

        for (size_t each = 0u; each < 3u; ++each)
        {
            const float* const normal =
                &_mesh->normals[(size_t)face[each] * 3u];

            way = d_vec3d_add(way,
                              d_vec3d_make((double)normal[0],
                                           (double)normal[1],
                                           (double)normal[2]));
        }

        // a face of no size, where a pole is, looks nowhere
        out = ( (out) &&
                ( (d_vec3d_length(looks) <= 1e-9) ||
                  (d_vec3d_dot(looks,
                               way) > 0.0) ) );
    }

    return out;
}

/**
 * @brief Whether a solid is as large as it should be, is whole and looks out;
 *        and lets go of it.
 *
 * @param[in,out] _mesh    the solid.
 * @param[in]     _made    whether there was memory for it.
 * @param[in]     _wanted  how much is in it.
 * @param[in]     _part    how much of that it may be off.
 * @return true if so.
 */
static
bool
d_internal_tests_render3d_solid(
    struct dj_mesh3d* _mesh,
    bool              _made,
    double            _wanted,
    double            _part
)
{
    const bool held = ( (_made)                                       &&
                        (d_mesh3d_is_sound(_mesh))                    &&
                        (d_internal_tests_render3d_looks_out(_mesh))  &&
                        (d_tests_render3d_near(d_tests_render3d_inside(_mesh),
                                               _wanted,
                                               _part)) );

    d_mesh3d_release(_mesh);

    return held;
}

/*
d_tests_render3d_mesh_points
  - x and y give z, by the right hand
  - a way of 2, 3 and 6 is 7 long, and nothing has no way it goes
*/
bool
d_tests_render3d_mesh_points(void)
{
    const struct dj_vec3d x    = d_vec3d_make(1.0,
                                              0.0,
                                              0.0);
    const struct dj_vec3d y    = d_vec3d_make(0.0,
                                              1.0,
                                              0.0);
    const struct dj_vec3d z    = d_vec3d_cross(x,
                                               y);
    const struct dj_vec3d far  = d_vec3d_make(2.0,
                                              3.0,
                                              6.0);
    const struct dj_vec3d none = d_vec3d_unit(d_vec3d_make(0.0,
                                                           0.0,
                                                           0.0));

    D_TEST_EXPECT( (z.x == 0.0)  &&
                   (z.y == 0.0)  &&
                   (z.z == 1.0)  &&
                   (d_vec3d_dot(x,
                                y) == 0.0) );
    D_TEST_EXPECT(d_vec3d_length(far) == 7.0);
    D_TEST_EXPECT(d_tests_render3d_near(d_vec3d_length(d_vec3d_unit(far)),
                                        1.0,
                                        1e-12));
    D_TEST_EXPECT( (none.x == 0.0)  &&
                   (none.y == 0.0)  &&
                   (none.z == 0.0) );

    return true;
}

/*
d_tests_render3d_mesh_solids
  - a box, a ball, a cylinder, a cone, a ring and a line: how much is in each is
    what geometry says, less what its flat faces cut off
  - each is whole: every point is somewhere, and no face looks in
*/
bool
d_tests_render3d_mesh_solids(void)
{
    static const struct dj_vec3d LINE[2] =
        { { 0.0, 0.0, 0.0 }, { 5.0, 0.0, 0.0 } };
    const double                 pi      = D_TESTS_RENDER3D_PI;
    struct dj_mesh3d             mesh;
    bool                         made    = false;

    d_mesh3d_init(&mesh);
    made = d_mesh3d_add_box(&mesh,
                            d_vec3d_make(1.0,
                                         2.0,
                                         3.0));
    D_TEST_EXPECT(d_internal_tests_render3d_solid(&mesh,
                                                  made,
                                                  6.0,
                                                  1e-6));
    made = d_mesh3d_add_ball(&mesh,
                             2.0,
                             24u);
    D_TEST_EXPECT(d_internal_tests_render3d_solid(&mesh,
                                                  made,
                                                  pi * 32.0 / 3.0,
                                                  0.02));
    made = d_mesh3d_add_cone(&mesh,
                             1.0,
                             1.0,
                             3.0,
                             48u);
    D_TEST_EXPECT(d_internal_tests_render3d_solid(&mesh,
                                                  made,
                                                  pi * 3.0,
                                                  0.01));
    made = d_mesh3d_add_cone(&mesh,
                             2.0,
                             0.0,
                             3.0,
                             48u);
    D_TEST_EXPECT(d_internal_tests_render3d_solid(&mesh,
                                                  made,
                                                  pi * 4.0,
                                                  0.01));
    made = d_mesh3d_add_ring(&mesh,
                             3.0,
                             1.0,
                             64u);
    D_TEST_EXPECT(d_internal_tests_render3d_solid(&mesh,
                                                  made,
                                                  2.0 * pi * pi * 3.0 * 0.25,
                                                  0.04));

    // a line is as much as ten sides of it have, and has ends
    made = d_mesh3d_add_tube(&mesh,
                             LINE,
                             2u,
                             0.4,
                             10u);
    D_TEST_EXPECT(d_internal_tests_render3d_solid(
                      &mesh,
                      made,
                      5.0 * 0.04 * sin(pi / 5.0) * 5.0,
                      0.35));

    return true;
}

/*
d_tests_render3d_mesh_placed
  - a solid is turned about x, then y, then z, and then moved, and is as large
    as it was
  - what is placed from a point on leaves those before it
  - a copy is its own; one with another is as large as both
*/
bool
d_tests_render3d_mesh_placed(void)
{
    struct dj_mesh3d mesh;  // filled before they are read
    struct dj_mesh3d copy;
    struct dj_vec3d  low  = d_vec3d_make(HUGE_VAL,
                                         HUGE_VAL,
                                         HUGE_VAL);
    struct dj_vec3d  high = d_vec3d_make(-HUGE_VAL,
                                         -HUGE_VAL,
                                         -HUGE_VAL);

    d_mesh3d_init(&mesh);
    D_TEST_REQUIRE(d_mesh3d_add_box(&mesh,
                                    d_vec3d_make(4.0,
                                                 1.0,
                                                 1.0)));
    d_mesh3d_place(&mesh,
                   0u,
                   d_vec3d_make(0.0,
                                90.0,
                                0.0),
                   d_vec3d_make(10.0,
                                0.0,
                                0.0));
    d_mesh3d_bounds(&mesh,
                    &low,
                    &high);
    D_TEST_EXPECT( (fabs(low.x - 9.5) < 1e-5) &&
                   (fabs(high.x - 10.5) < 1e-5) );
    D_TEST_EXPECT( (fabs(low.z + 2.0) < 1e-5) &&
                   (fabs(high.z - 2.0) < 1e-5) );
    D_TEST_EXPECT( (d_tests_render3d_near(d_tests_render3d_inside(&mesh),
                                          4.0,
                                          1e-5)) &&
                   (d_internal_tests_render3d_looks_out(&mesh)) );

    const uint32_t before = mesh.point_count;

    D_TEST_REQUIRE(d_mesh3d_add_box(&mesh,
                                    d_vec3d_make(1.0,
                                                 1.0,
                                                 1.0)));
    d_mesh3d_place(&mesh,
                   before,
                   d_vec3d_make(0.0,
                                0.0,
                                0.0),
                   d_vec3d_make(-10.0,
                                0.0,
                                0.0));
    d_mesh3d_bounds(&mesh,
                    &low,
                    &high);
    D_TEST_EXPECT( (fabs(low.x + 10.5) < 1e-5) &&
                   (fabs(high.x - 10.5) < 1e-5) );
    D_TEST_REQUIRE( (d_mesh3d_copy(&copy,
                                   &mesh)) &&
                    (d_mesh3d_add(&copy,
                                  &mesh)) );
    D_TEST_EXPECT( (copy.point_count == (mesh.point_count * 2u)) &&
                   (copy.points != mesh.points) );
    D_TEST_EXPECT(d_tests_render3d_near(d_tests_render3d_inside(&copy),
                                        10.0,
                                        1e-5));
    d_mesh3d_release(&copy);
    d_mesh3d_release(&mesh);
    D_TEST_EXPECT( (mesh.points == NULL) &&
                   (mesh.point_count == 0u) );

    return true;
}

/*
d_tests_render3d_mesh_wrong
  - a face of a point there is not is left out, and so is one of no size
  - a mesh with a point that is nowhere, or without a face, is not sound
  - a line through no point is nothing
*/
bool
d_tests_render3d_mesh_wrong(void)
{
    static const struct dj_vec3d FOUR[4] =
        { { 0.0, 0.0, 0.0 }, { 1.0, 0.0, 0.0 }, { 0.0, 1.0, 0.0 },
          { 0.0, 0.0, 1.0 } };
    static const uint32_t        FACES[18] =
        { 0u, 2u, 1u, 0u, 1u, 3u, 0u, 3u, 2u, 1u, 2u, 3u, 0u, 1u, 9u, 1u, 1u,
          2u };
    struct dj_mesh3d             mesh;

    d_mesh3d_init(&mesh);
    D_TEST_EXPECT(!d_mesh3d_is_sound(&mesh));
    D_TEST_EXPECT(d_mesh3d_add_faces(&mesh,
                                     FOUR,
                                     4u,
                                     FACES,
                                     6u));
    D_TEST_EXPECT( (mesh.face_count == 4u) &&
                   (d_tests_render3d_near(d_tests_render3d_inside(&mesh),
                                          1.0 / 6.0,
                                          1e-5)) );
    D_TEST_EXPECT(d_mesh3d_is_sound(&mesh));
    mesh.points[4] = NAN;
    D_TEST_EXPECT(!d_mesh3d_is_sound(&mesh));
    d_mesh3d_release(&mesh);
    D_TEST_EXPECT( (d_mesh3d_add_tube(&mesh,
                                      NULL,
                                      0u,
                                      1.0,
                                      8u)) &&
                   (mesh.face_count == 0u) );
    d_mesh3d_release(&mesh);

    return true;
}

/*
d_tests_render3d_mesh_smooth
  - the way out at a point is that of the faces about it together, 1 long, and
    none for a point of no face
  - a mesh has no shades until it is given them; those it is given first are 0
*/
bool
d_tests_render3d_mesh_smooth(void)
{
    struct dj_mesh3d mesh;
    bool             out  = true;
    uint32_t         none = 0u;

    d_mesh3d_init(&mesh);
    D_TEST_REQUIRE(d_mesh3d_add_ball(&mesh,
                                     1.0,
                                     16u));

    for (size_t at = 0u; at < ((size_t)mesh.point_count * 3u); ++at)
    {
        mesh.normals[at] = 0.0f;
    }

    D_TEST_REQUIRE(d_mesh3d_smooth(&mesh));

    for (uint32_t at = 0u; at < mesh.point_count; ++at)
    {
        const float* const    normal = &mesh.normals[(size_t)at * 3u];
        const struct dj_vec3d way    = d_vec3d_make((double)normal[0],
                                                    (double)normal[1],
                                                    (double)normal[2]);

        // on a ball about the middle the way out is where the point is; at a
        // pole one point is of no face that has a size
        if (d_vec3d_length(way) == 0.0)
        {
            ++none;

            continue;
        }

        out = ( (out)                                     &&
                (fabs(d_vec3d_length(way) - 1.0) < 1e-5)  &&
                (d_vec3d_dot(way,
                             d_mesh3d_at(&mesh,
                                         at)) > 0.97) );
    }

    D_TEST_EXPECT( (out) &&
                   (none <= 2u) );
    D_TEST_EXPECT( (mesh.shades == NULL)     &&
                   (d_mesh3d_shaded(&mesh))  &&
                   (mesh.shades != NULL)     &&
                   (mesh.shades[5] == 0.0f) );
    d_mesh3d_release(&mesh);

    return true;
}
