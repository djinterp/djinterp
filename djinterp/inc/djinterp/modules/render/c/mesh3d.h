/*******************************************************************************
* djinterp [render]                                                     mesh3d.h
*
* A solid as faces: points, each with the way the solid looks there, and three
* points a face. The solids there are, each made about the origin with its
* normals out and its edges sharp where its own are; and any other, by its
* points and its faces.
*   Each function adds to what a mesh has, so one mesh may be of many parts, and
* what was added last can be turned and moved without the rest.
*
* HOW TO USE
* ----------
*     struct dj_mesh3d mesh;
*
*     d_mesh3d_init(&mesh);
*     d_mesh3d_add_cone(&mesh, 0.6, 0.0, 1.2, 48u);
*
*     const uint32_t from = mesh.point_count;
*
*     d_mesh3d_add_ball(&mesh, 0.2, 24u);
*     d_mesh3d_place(&mesh, from, d_vec3d_make(0.0, 0.0, 0.0),
*                   d_vec3d_make(0.0, 0.8, 0.0));     // the ball on its tip
*     d_mesh3d_release(&mesh);
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/render/c/mesh3d.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  MESHES
    ------
    1.  The type
         1.  dj_mesh3d
    2.  Its life
         1.  d_mesh3d_init
         2.  d_mesh3d_release
         3.  d_mesh3d_copy
    3.  Point by point
         1.  d_mesh3d_reserve
         2.  d_mesh3d_point
         3.  d_mesh3d_face
         4.  d_mesh3d_at
2.  SOLIDS
    ------
    1.  Those there are
         1.  d_mesh3d_add_box
         2.  d_mesh3d_add_ball
         3.  d_mesh3d_add_cone
         4.  d_mesh3d_add_ring
         5.  d_mesh3d_add_tube
    2.  Any other
         1.  d_mesh3d_add_faces
         2.  d_mesh3d_add
3.  CHANGING ONE
    ------------
    1.  Where it is
         1.  d_mesh3d_place
    2.  How it looks
         1.  d_mesh3d_shaded
         2.  d_mesh3d_smooth
    3.  Asking it
         1.  d_mesh3d_is_sound
         2.  d_mesh3d_bounds
*/

#ifndef DJINTERP_C_RENDER_MESH3D_H
#define DJINTERP_C_RENDER_MESH3D_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t, NULL
// djinterp
#include "../../../c/djinterp.h"  // framework root
#include "./vec3d.h"              // dj_vec3d
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  MESHES
//==============================================================================

// 1.1    The type
//------------------------------------------------------------------------------
// 1.1.1
// dj_mesh3d
//   struct: points and faces. A face's points run counterclockwise as one
// looks at it from outside.
struct dj_mesh3d
{
    float*    points;   // three numbers each
    float*    normals;  // the same: the way out of the solid there
    float*    shades;   // one each, 0 to 1: where in a run of colours it is;
                        // NULL for a mesh of one colour
    uint32_t  point_count;
    uint32_t  point_room;
    uint32_t* faces;    // three points each, by their numbers
    uint32_t  face_count;
    uint32_t  face_room;
};

// 1.2    Its life
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief Makes a mesh of nothing, which holds no memory.
 *
 * @param[out] _mesh  the mesh.
 */
D_STATIC_INLINE
void
d_mesh3d_init(
    struct dj_mesh3d* _mesh
)
{
    _mesh->points      = NULL;
    _mesh->normals     = NULL;
    _mesh->shades      = NULL;
    _mesh->point_count = 0u;
    _mesh->point_room  = 0u;
    _mesh->faces       = NULL;
    _mesh->face_count  = 0u;
    _mesh->face_room   = 0u;

    return;
}

// 1.2.2
/**
 * @brief Frees a mesh's memory, and leaves nothing of it.
 *
 * @param[in,out] _mesh  the mesh.
 */
void
d_mesh3d_release(
    struct dj_mesh3d* _mesh
);

// 1.2.3
/**
 * @brief Copies a mesh.
 *
 * @param[out] _out   receives the copy, which d_mesh3d_release frees.
 * @param[in]  _from  the mesh.
 * @return true, or false without memory, _out of nothing.
 */
bool
d_mesh3d_copy(
    struct dj_mesh3d*       _out,
    const struct dj_mesh3d* _from
);

// 1.3    Point by point
//------------------------------------------------------------------------------
// 1.3.1
/**
 * @brief Sees that a mesh has room for some more points and faces.
 *
 * @param[in,out] _mesh    the mesh.
 * @param[in]     _points  how many more points.
 * @param[in]     _faces   how many more faces.
 * @return true, or false without memory, the mesh as it was.
 */
bool
d_mesh3d_reserve(
    struct dj_mesh3d* _mesh,
    size_t            _points,
    size_t            _faces
);

// 1.3.2
/**
 * @brief Adds a point a mesh has room for.
 *
 * @param[in,out] _mesh    the mesh.
 * @param[in]     _at      where it is.
 * @param[in]     _normal  the way out of the solid there.
 * @return its number.
 */
D_STATIC_INLINE
uint32_t
d_mesh3d_point(
    struct dj_mesh3d* _mesh,
    struct dj_vec3d   _at,
    struct dj_vec3d   _normal
)
{
    const uint32_t which  = _mesh->point_count;
    float*         point  = &_mesh->points[(size_t)which * 3u];
    float*         normal = &_mesh->normals[(size_t)which * 3u];

    point[0]            = (float)_at.x;
    point[1]            = (float)_at.y;
    point[2]            = (float)_at.z;
    normal[0]           = (float)_normal.x;
    normal[1]           = (float)_normal.y;
    normal[2]           = (float)_normal.z;
    _mesh->point_count += 1u;

    return which;
}

// 1.3.3
/**
 * @brief Adds a face a mesh has room for.
 *
 * @param[in,out] _mesh  the mesh.
 * @param[in]     _a     its points, counterclockwise as one looks at it.
 * @param[in]     _b     the second.
 * @param[in]     _c     the third.
 */
D_STATIC_INLINE
void
d_mesh3d_face(
    struct dj_mesh3d* _mesh,
    uint32_t          _a,
    uint32_t          _b,
    uint32_t          _c
)
{
    uint32_t* face = &_mesh->faces[(size_t)_mesh->face_count * 3u];

    face[0]            = _a;
    face[1]            = _b;
    face[2]            = _c;
    _mesh->face_count += 1u;

    return;
}

// 1.3.4
/**
 * @brief Where a point is.
 *
 * @param[in] _mesh   the mesh.
 * @param[in] _point  its number.
 * @return it.
 */
D_STATIC_INLINE
struct dj_vec3d
d_mesh3d_at(
    const struct dj_mesh3d* _mesh,
    uint32_t                _point
)
{
    const float* at = &_mesh->points[(size_t)_point * 3u];

    return d_vec3d_make((double)at[0],
                        (double)at[1],
                        (double)at[2]);
}


//==============================================================================
// 2.  SOLIDS
//==============================================================================

// 2.1    Those there are
//------------------------------------------------------------------------------
// 2.1.1
/**
 * @brief Adds a box.
 *
 * @param[in,out] _mesh  the mesh.
 * @param[in]     _size  how wide, how high and how deep.
 * @return true, or false without memory, the mesh as it was.
 */
bool
d_mesh3d_add_box(
    struct dj_mesh3d* _mesh,
    struct dj_vec3d   _size
);

// 2.1.2
/**
 * @brief Adds a ball.
 *
 * @param[in,out] _mesh    the mesh.
 * @param[in]     _radius  its radius.
 * @param[in]     _steps   how many rows there are from pole to pole; 24 is
 *                         smooth.
 * @return true, or false without memory, the mesh as it was.
 */
bool
d_mesh3d_add_ball(
    struct dj_mesh3d* _mesh,
    double            _radius,
    uint32_t          _steps
);

// 2.1.3
/**
 * @brief Adds what is round about y and has a radius at its foot and one at its
 *        top: a cylinder where they are alike, a cone where one is 0.
 *
 * @param[in,out] _mesh    the mesh.
 * @param[in]     _foot    the radius at its foot.
 * @param[in]     _top     at its top.
 * @param[in]     _height  how high it is.
 * @param[in]     _steps   how many faces go round; 48 is smooth.
 * @return true, or false without memory, the mesh as it was.
 */
bool
d_mesh3d_add_cone(
    struct dj_mesh3d* _mesh,
    double            _foot,
    double            _top,
    double            _height,
    uint32_t          _steps
);

// 2.1.4
/**
 * @brief Adds a ring that lies flat.
 *
 * @param[in,out] _mesh    the mesh.
 * @param[in]     _radius  of the middle of its thickness.
 * @param[in]     _thick   how thick it is.
 * @param[in]     _steps   how many faces go round; 64 is smooth.
 * @return true, or false without memory, the mesh as it was.
 */
bool
d_mesh3d_add_ring(
    struct dj_mesh3d* _mesh,
    double            _radius,
    double            _thick,
    uint32_t          _steps
);

// 2.1.5
/**
 * @brief Adds a round line through some points.
 *
 * @param[in,out] _mesh    the mesh.
 * @param[in]     _points  the points, one after another.
 * @param[in]     _count   how many.
 * @param[in]     _thick   how thick it is.
 * @param[in]     _steps   how many faces go round.
 * @return true, or false without memory, the mesh as it was.
 */
bool
d_mesh3d_add_tube(
    struct dj_mesh3d*      _mesh,
    const struct dj_vec3d* _points,
    uint32_t               _count,
    double                 _thick,
    uint32_t               _steps
);

// 2.2    Any other
//------------------------------------------------------------------------------
// 2.2.1
/**
 * @brief Adds flat faces, three points each, by their numbers. A number that is
 *        no point's leaves its face out, and so does a face of no size.
 *
 * @param[in,out] _mesh        the mesh.
 * @param[in]     _points      the points.
 * @param[in]     _count       how many.
 * @param[in]     _faces       the faces, three numbers of points each,
 *                             counterclockwise as one looks at them.
 * @param[in]     _face_count  how many faces.
 * @return true, or false without memory, the mesh as it was.
 */
bool
d_mesh3d_add_faces(
    struct dj_mesh3d*      _mesh,
    const struct dj_vec3d* _points,
    uint32_t               _count,
    const uint32_t*        _faces,
    uint32_t               _face_count
);

// 2.2.2
/**
 * @brief Adds what another mesh has.
 *
 * @param[in,out] _mesh   the mesh.
 * @param[in]     _other  the other, which is not changed.
 * @return true, or false without memory, the mesh as it was.
 */
bool
d_mesh3d_add(
    struct dj_mesh3d*       _mesh,
    const struct dj_mesh3d* _other
);


//==============================================================================
// 3.  CHANGING ONE
//==============================================================================

// 3.1    Where it is
//------------------------------------------------------------------------------
// 3.1.1
/**
 * @brief Turns what was added from some point on, about x, then y, then z, and
 *        then moves it.
 *
 * @param[in,out] _mesh  the mesh.
 * @param[in]     _from  the number of the first point; 0 for all of it.
 * @param[in]     _turn  by how much, in degrees.
 * @param[in]     _at    how far.
 */
void
d_mesh3d_place(
    struct dj_mesh3d* _mesh,
    uint32_t          _from,
    struct dj_vec3d   _turn,
    struct dj_vec3d   _at
);

// 3.2    How it looks
//------------------------------------------------------------------------------
// 3.2.1
/**
 * @brief Gives a mesh a shade a point, 0 for those there are, where it has
 *        none.
 *
 * @param[in,out] _mesh  the mesh.
 * @return true, or false without memory or for a mesh with no room for a point.
 */
bool
d_mesh3d_shaded(
    struct dj_mesh3d* _mesh
);

// 3.2.2
/**
 * @brief Gives every point the way out of the faces about it, for a mesh with
 *        no sharp edge; a point of no face is given none.
 *
 * @param[in,out] _mesh  the mesh.
 * @return true, or false without memory, the mesh as it was.
 */
bool
d_mesh3d_smooth(
    struct dj_mesh3d* _mesh
);

// 3.3    Asking it
//------------------------------------------------------------------------------
// 3.3.1
/**
 * @brief Whether a mesh is one a picture can be made of: it has a face, and
 *        every point of it is somewhere.
 *
 * @param[in] _mesh  the mesh.
 * @return true if so.
 */
bool
d_mesh3d_is_sound(
    const struct dj_mesh3d* _mesh
);

// 3.3.2
/**
 * @brief Widens a box to hold a mesh.
 *
 * @param[in]     _mesh  the mesh.
 * @param[in,out] _low   its low corner; HUGE_VAL three times for a box of
 *                       nothing.
 * @param[in,out] _high  its high corner; -HUGE_VAL three times for that.
 */
void
d_mesh3d_bounds(
    const struct dj_mesh3d* _mesh,
    struct dj_vec3d*        _low,
    struct dj_vec3d*        _high
);

D_EXTERN_C_END


#endif  // DJINTERP_C_RENDER_MESH3D_H
