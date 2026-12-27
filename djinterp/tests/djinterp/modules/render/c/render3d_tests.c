/*******************************************************************************
* djinterp [render]                                             render3d_tests.c
*
* What the 3D side's suite shares: numbers that are near each other, and how
* much is in a mesh.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/render/c/render3d_tests.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "./render3d_tests.h"  // corresponding header

// std
#include <math.h>    // fabs
#include <stddef.h>  // size_t


/*
d_tests_render3d_near
  By the size of what is wanted.
*/
bool
d_tests_render3d_near(
    double _found,
    double _wanted,
    double _part
)
{
    return fabs(_found - _wanted) <= (fabs(_wanted) * _part);
}

/*
d_tests_render3d_inside
  A pyramid from the middle to each face, by the way it looks.
*/
double
d_tests_render3d_inside(
    const struct dj_mesh3d* _mesh
)
{
    double all = 0.0;

    for (size_t at = 0u; at < _mesh->face_count; ++at)
    {
        const uint32_t* const face = &_mesh->faces[at * 3u];
        const struct dj_vec3d out  = d_vec3d_cross(d_mesh3d_at(_mesh,
                                                               face[1]),
                                                   d_mesh3d_at(_mesh,
                                                               face[2]));

        all += d_vec3d_dot(d_mesh3d_at(_mesh,
                                       face[0]),
                           out) / 6.0;
    }

    return all;
}
