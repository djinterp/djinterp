/*******************************************************************************
* djinterp [render]                                                     mesh3d.c
*
*   The solids there are, point by point (mesh3d.h).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/render/c/mesh3d.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/render/c/mesh3d.h"  // its header
// std
#include <math.h>    // cos, fabs, round, sin, sqrt
#include <stddef.h>  // size_t, NULL
#include <stdlib.h>  // free
#include <string.h>  // memcpy
// djinterp
#include "./render_room.h"  // d_render_internal_room


//==============================================================================
// 1.  MESHES
//==============================================================================

/*
d_mesh3d_release
  Its four arrays.
*/
void
d_mesh3d_release(
    struct dj_mesh3d* _mesh
)
{
    free(_mesh->points);
    free(_mesh->normals);
    free(_mesh->shades);
    free(_mesh->faces);
    d_mesh3d_init(_mesh);

    return;
}

/*
d_mesh3d_copy
  Added to nothing.
*/
bool
d_mesh3d_copy(
    struct dj_mesh3d*       _out,
    const struct dj_mesh3d* _from
)
{
    d_mesh3d_init(_out);

    return d_mesh3d_add(_out,
                        _from);
}

/*
d_mesh3d_reserve
  The arrays of the points share one count.
*/
bool
d_mesh3d_reserve(
    struct dj_mesh3d* _mesh,
    size_t            _points,
    size_t            _faces
)
{
    const size_t points = _mesh->point_count + _points;
    uint32_t     room[3] =
        { _mesh->point_room, _mesh->point_room, _mesh->point_room };
    bool whole = ( (d_render_internal_room((void**)&_mesh->points,
                                           &room[0],
                                           points,
                                           3u * sizeof(float))) &&
                   (d_render_internal_room((void**)&_mesh->normals,
                                           &room[1],
                                           points,
                                           3u * sizeof(float))) );

    if ( (whole) &&
         (_mesh->shades) )
    {
        whole = d_render_internal_room((void**)&_mesh->shades,
                                       &room[2],
                                       points,
                                       sizeof(float));
    }

    // each has grown alike, or what is left of the old room is all there is
    _mesh->point_room = (whole) ? room[0] : _mesh->point_room;

    return ( (whole) &&
             (d_render_internal_room((void**)&_mesh->faces,
                                     &_mesh->face_room,
                                     _mesh->face_count + _faces,
                                     3u * sizeof(uint32_t))) );
}


//==============================================================================
// 2.  SOLIDS
//==============================================================================

// PI
//   constant: half a turn.
#define PI 3.14159265358979323846

/**
 * @brief Joins two rows of points, one after another in the mesh, by faces that
 *        look out where the rows run counterclockwise, the first below.
 *
 * @param[in,out] _mesh   the mesh.
 * @param[in]     _below  the first point of the one.
 * @param[in]     _above  of the other.
 * @param[in]     _steps  how many faces are side by side, each in two.
 */
static
void
d_internal_mesh3d_strip(
    struct dj_mesh3d* _mesh,
    uint32_t          _below,
    uint32_t          _above,
    uint32_t          _steps
)
{
    for (uint32_t at = 0u; at < _steps; ++at)
    {
        const uint32_t a = _below + at;
        const uint32_t b = _above + at;

        d_mesh3d_face(_mesh,
                      a,
                      a + 1u,
                      b + 1u);
        d_mesh3d_face(_mesh,
                      a,
                      b + 1u,
                      b);
    }

    return;
}

/**
 * @brief Adds a flat round end, looking up or down.
 *
 * @param[in,out] _mesh    the mesh.
 * @param[in]     _radius  its radius; nothing is there for 0.
 * @param[in]     _height  how high it is.
 * @param[in]     _up      which way it looks.
 * @param[in]     _steps   how many faces go round.
 */
static
void
d_internal_mesh3d_disc(
    struct dj_mesh3d* _mesh,
    double            _radius,
    double            _height,
    bool              _up,
    uint32_t          _steps
)
{
    const struct dj_vec3d normal = d_vec3d_make(0.0,
                                                (_up) ? 1.0 : -1.0,
                                                0.0);
    const uint32_t        middle = d_mesh3d_point(_mesh,
                                                  d_vec3d_make(0.0,
                                                               _height,
                                                               0.0),
                                                  normal);
    uint32_t              last   = 0u;

    if (_radius <= 0.0)
    {
        return;
    }

    for (uint32_t at = 0u; at <= _steps; ++at)
    {
        const double   turn = (2.0 * PI * (double)at) / (double)_steps;
        const uint32_t now  = d_mesh3d_point(_mesh,
                                             d_vec3d_make(sin(turn) * _radius,
                                                          _height,
                                                          cos(turn) * _radius),
                                             normal);

        if (at > 0u)
        {
            d_mesh3d_face(_mesh,
                          middle,
                          (_up) ? last : now,
                          (_up) ? now : last);
        }

        last = now;
    }

    return;
}

/**
 * @brief Adds one side of a box.
 *
 * @param[in,out] _mesh   the mesh.
 * @param[in]     _size   the box's.
 * @param[in]     _out    the way it looks.
 * @param[in]     _right  the way from left to right on it.
 */
static
void
d_internal_mesh3d_side(
    struct dj_mesh3d* _mesh,
    struct dj_vec3d   _size,
    struct dj_vec3d   _out,
    struct dj_vec3d   _right
)
{
    static const double   ACROSS[4] = { -1.0, 1.0, 1.0, -1.0 };
    static const double   UP[4]     = { -1.0, -1.0, 1.0, 1.0 };
    const struct dj_vec3d up        = d_vec3d_cross(_out,
                                                    _right);
    const uint32_t        first     = _mesh->point_count;

    for (size_t at = 0u; at < 4u; ++at)
    {
        struct dj_vec3d place = d_vec3d_add(d_vec3d_add(_out,
                                                        d_vec3d_scale(
                                                            _right,
                                                            ACROSS[at])),
                                            d_vec3d_scale(up,
                                                          UP[at]));

        place.x *= _size.x / 2.0;
        place.y *= _size.y / 2.0;
        place.z *= _size.z / 2.0;
        (void)d_mesh3d_point(_mesh,
                             place,
                             _out);
    }

    d_mesh3d_face(_mesh,
                  first,
                  first + 1u,
                  first + 2u);
    d_mesh3d_face(_mesh,
                  first,
                  first + 2u,
                  first + 3u);

    return;
}

/*
d_mesh3d_add_box
  Four points a side, for its edges to be sharp.
*/
bool
d_mesh3d_add_box(
    struct dj_mesh3d* _mesh,
    struct dj_vec3d   _size
)
{
    if (!d_mesh3d_reserve(_mesh,
                          24u,
                          12u))
    {
        return false;
    }

    for (int side = 0; side < 2; ++side)
    {
        const double way = (side == 0) ? 1.0 : -1.0;

        d_internal_mesh3d_side(_mesh,
                               _size,
                               d_vec3d_make(way,
                                            0.0,
                                            0.0),
                               d_vec3d_make(0.0,
                                            0.0,
                                            -way));
    }

    for (int side = 0; side < 2; ++side)
    {
        const double way = (side == 0) ? 1.0 : -1.0;

        d_internal_mesh3d_side(_mesh,
                               _size,
                               d_vec3d_make(0.0,
                                            way,
                                            0.0),
                               d_vec3d_make(1.0,
                                            0.0,
                                            0.0));
    }

    for (int side = 0; side < 2; ++side)
    {
        const double way = (side == 0) ? 1.0 : -1.0;

        d_internal_mesh3d_side(_mesh,
                               _size,
                               d_vec3d_make(0.0,
                                            0.0,
                                            way),
                               d_vec3d_make(way,
                                            0.0,
                                            0.0));
    }

    return true;
}

/*
d_mesh3d_add_ball
  Rows of points from pole to pole.
*/
bool
d_mesh3d_add_ball(
    struct dj_mesh3d* _mesh,
    double            _radius,
    uint32_t          _steps
)
{
    const uint32_t rows  = (_steps < 3u) ? 3u : _steps;
    const uint32_t round = rows * 2u;

    if (!d_mesh3d_reserve(_mesh,
                          ((size_t)rows + 1u) * ((size_t)round + 1u),
                          (size_t)rows * round * 2u))
    {
        return false;
    }

    for (uint32_t row = 0u; row <= rows; ++row)
    {
        const double   rise = (PI * (double)row) / (double)rows;
        const uint32_t next = _mesh->point_count;

        for (uint32_t at = 0u; at <= round; ++at)
        {
            const double          turn =
                (2.0 * PI * (double)at) / (double)round;
            const struct dj_vec3d out  = d_vec3d_make(sin(rise) * sin(turn),
                                                      -cos(rise),
                                                      sin(rise) * cos(turn));

            (void)d_mesh3d_point(_mesh,
                                 d_vec3d_scale(out,
                                               _radius),
                                 out);
        }

        if (row > 0u)
        {
            d_internal_mesh3d_strip(_mesh,
                                    next - (round + 1u),
                                    next,
                                    round);
        }
    }

    return true;
}

/*
d_mesh3d_add_cone
  Its side, and then its two ends.
*/
bool
d_mesh3d_add_cone(
    struct dj_mesh3d* _mesh,
    double            _foot,
    double            _top,
    double            _height,
    uint32_t          _steps
)
{
    const uint32_t steps = (_steps < 3u) ? 3u : _steps;
    const double   half  = _height / 2.0;

    // its side leans in by as much as it narrows
    const double   lean  = _foot - _top;
    const double   slant = sqrt((lean * lean) + (_height * _height));
    const double   out   = (slant > 0.0) ? (_height / slant) : 0.0;
    const double   up    = (slant > 0.0) ? (lean / slant) : 1.0;
    const uint32_t first = _mesh->point_count;

    if (!d_mesh3d_reserve(_mesh,
                          ((size_t)steps * 4u) + 6u,
                          (size_t)steps * 4u))
    {
        return false;
    }

    for (int end = 0; end < 2; ++end)
    {
        const double radius = (end == 0) ? _foot : _top;

        for (uint32_t at = 0u; at <= steps; ++at)
        {
            const double turn = (2.0 * PI * (double)at) / (double)steps;
            const double x    = sin(turn);
            const double z    = cos(turn);

            (void)d_mesh3d_point(_mesh,
                                 d_vec3d_make(x * radius,
                                              (end == 0) ? -half : half,
                                              z * radius),
                                 d_vec3d_make(x * out,
                                              up,
                                              z * out));
        }
    }

    d_internal_mesh3d_strip(_mesh,
                            first,
                            first + steps + 1u,
                            steps);
    d_internal_mesh3d_disc(_mesh,
                           _foot,
                           -half,
                           false,
                           steps);
    d_internal_mesh3d_disc(_mesh,
                           _top,
                           half,
                           true,
                           steps);

    return true;
}

/*
d_mesh3d_add_ring
  Rows of points round the thickness of it.
*/
bool
d_mesh3d_add_ring(
    struct dj_mesh3d* _mesh,
    double            _radius,
    double            _thick,
    uint32_t          _steps
)
{
    const uint32_t steps = (_steps < 3u) ? 3u : _steps;
    const uint32_t about = (steps < 32u) ? 8u : (steps / 4u);
    const double   half  = _thick / 2.0;

    if (!d_mesh3d_reserve(_mesh,
                          ((size_t)about + 1u) * ((size_t)steps + 1u),
                          (size_t)about * steps * 2u))
    {
        return false;
    }

    for (uint32_t row = 0u; row <= about; ++row)
    {
        const double   rise = (2.0 * PI * (double)row) / (double)about;
        const uint32_t next = _mesh->point_count;

        for (uint32_t at = 0u; at <= steps; ++at)
        {
            const double          turn   =
                (2.0 * PI * (double)at) / (double)steps;
            const struct dj_vec3d way    = d_vec3d_make(sin(turn),
                                                        0.0,
                                                        cos(turn));
            struct dj_vec3d       normal = d_vec3d_scale(way,
                                                         cos(rise));

            normal.y = sin(rise);
            (void)d_mesh3d_point(_mesh,
                                 d_vec3d_add(d_vec3d_scale(way,
                                                           _radius),
                                             d_vec3d_scale(normal,
                                                           half)),
                                 normal);
        }

        if (row > 0u)
        {
            d_internal_mesh3d_strip(_mesh,
                                    next - (steps + 1u),
                                    next,
                                    steps);
        }
    }

    return true;
}

/**
 * @brief Adds one piece of a round line.
 *
 * @param[in,out] _mesh   the mesh.
 * @param[in]     _from   where it begins.
 * @param[in]     _to     where it ends.
 * @param[in]     _half   half as thick as it is.
 * @param[in]     _steps  how many faces go round.
 */
static
void
d_internal_mesh3d_piece(
    struct dj_mesh3d* _mesh,
    struct dj_vec3d   _from,
    struct dj_vec3d   _to,
    double            _half,
    uint32_t          _steps
)
{
    const struct dj_vec3d way = d_vec3d_sub(_to,
                                            _from);
    const double          far = d_vec3d_length(way);

    // a piece of no length has no side
    if (far <= 1e-12)
    {
        return;
    }

    const struct dj_vec3d along = d_vec3d_make(way.x / far,
                                               way.y / far,
                                               way.z / far);
    const struct dj_vec3d side  =
        (fabs(along.y) < 0.9) ? d_vec3d_make(0.0,
                                             1.0,
                                             0.0) : d_vec3d_make(1.0,
                                                                 0.0,
                                                                 0.0);
    const struct dj_vec3d u     = d_vec3d_unit(d_vec3d_cross(side,
                                                             along));
    const struct dj_vec3d v     = d_vec3d_cross(along,
                                                u);
    const uint32_t        first = _mesh->point_count;

    for (int end = 0; end < 2; ++end)
    {
        for (uint32_t at = 0u; at <= _steps; ++at)
        {
            const double          turn   =
                (2.0 * PI * (double)at) / (double)_steps;
            const struct dj_vec3d normal =
                d_vec3d_add(d_vec3d_scale(u,
                                          cos(turn)),
                            d_vec3d_scale(v,
                                          sin(turn)));

            (void)d_mesh3d_point(_mesh,
                                 d_vec3d_add((end == 0) ? _from : _to,
                                             d_vec3d_scale(normal,
                                                           _half)),
                                 normal);
        }
    }

    d_internal_mesh3d_strip(_mesh,
                            first,
                            first + _steps + 1u,
                            _steps);

    return;
}

/*
d_mesh3d_add_tube
  Piece by piece, and a ball at every point.
*/
bool
d_mesh3d_add_tube(
    struct dj_mesh3d*      _mesh,
    const struct dj_vec3d* _points,
    uint32_t               _count,
    double                 _thick,
    uint32_t               _steps
)
{
    const uint32_t steps   = (_steps < 3u) ? 3u : _steps;
    const uint32_t knee    = (steps < 8u) ? 4u : (steps / 2u);
    const double   half    = _thick / 2.0;
    const size_t   corners =
        (((size_t)knee + 1u) * (((size_t)knee * 2u) + 1u)) +
        (((size_t)steps + 1u) * 2u);
    const size_t   faces   = ((size_t)knee * knee * 4u) + ((size_t)steps * 2u);

    if (!d_mesh3d_reserve(_mesh,
                          corners * _count,
                          faces * _count))
    {
        return false;
    }

    for (uint32_t at = 0u; (at + 1u) < _count; ++at)
    {
        d_internal_mesh3d_piece(_mesh,
                                _points[at],
                                _points[at + 1u],
                                half,
                                steps);
    }

    // round where two pieces meet, and at the ends
    for (uint32_t at = 0u; at < _count; ++at)
    {
        const uint32_t from = _mesh->point_count;

        (void)d_mesh3d_add_ball(_mesh,
                                half,
                                knee);
        d_mesh3d_place(_mesh,
                       from,
                       d_vec3d_make(0.0,
                                    0.0,
                                    0.0),
                       _points[at]);
    }

    return true;
}

/*
d_mesh3d_add_faces
  Each with points of its own, for its edges to be sharp.
*/
bool
d_mesh3d_add_faces(
    struct dj_mesh3d*      _mesh,
    const struct dj_vec3d* _points,
    uint32_t               _count,
    const uint32_t*        _faces,
    uint32_t               _face_count
)
{
    if (!d_mesh3d_reserve(_mesh,
                          (size_t)_face_count * 3u,
                          _face_count))
    {
        return false;
    }

    for (uint32_t at = 0u; at < _face_count; ++at)
    {
        const uint32_t* face = &_faces[(size_t)at * 3u];

        if ( (face[0] >= _count)  ||
             (face[1] >= _count)  ||
             (face[2] >= _count) )
        {
            continue;
        }

        const struct dj_vec3d a      = _points[face[0]];
        const struct dj_vec3d b      = _points[face[1]];
        const struct dj_vec3d c      = _points[face[2]];
        const struct dj_vec3d normal = d_vec3d_cross(d_vec3d_sub(b,
                                                                 a),
                                                     d_vec3d_sub(c,
                                                                 a));
        const double          size   = d_vec3d_length(normal);

        if (size > 0.0)
        {
            const struct dj_vec3d out   = d_vec3d_make(normal.x / size,
                                                       normal.y / size,
                                                       normal.z / size);
            const uint32_t        first = d_mesh3d_point(_mesh,
                                                         a,
                                                         out);

            (void)d_mesh3d_point(_mesh,
                                 b,
                                 out);
            (void)d_mesh3d_point(_mesh,
                                 c,
                                 out);
            d_mesh3d_face(_mesh,
                          first,
                          first + 1u,
                          first + 2u);
        }
    }

    return true;
}

/*
d_mesh3d_add
  Its points, and its faces by their new numbers.
*/
bool
d_mesh3d_add(
    struct dj_mesh3d*       _mesh,
    const struct dj_mesh3d* _other
)
{
    const uint32_t from = _mesh->point_count;

    if (_other->point_count == 0u)
    {
        return true;
    }

    if (!d_mesh3d_reserve(_mesh,
                          _other->point_count,
                          _other->face_count))
    {
        return false;
    }

    if ( (_other->shades) &&
         (!d_mesh3d_shaded(_mesh)) )
    {
        return false;
    }

    memcpy(&_mesh->points[(size_t)from * 3u],
           _other->points,
           (size_t)_other->point_count * 3u * sizeof(float));
    memcpy(&_mesh->normals[(size_t)from * 3u],
           _other->normals,
           (size_t)_other->point_count * 3u * sizeof(float));

    for (uint32_t at = 0u; ( (_mesh->shades) &&
                             (at < _other->point_count) ); ++at)
    {
        _mesh->shades[from + at] = (_other->shades) ? _other->shades[at] : 0.0f;
    }

    _mesh->point_count += _other->point_count;

    for (uint32_t at = 0u; at < _other->face_count; ++at)
    {
        const uint32_t* face = &_other->faces[(size_t)at * 3u];

        d_mesh3d_face(_mesh,
                      from + face[0],
                      from + face[1],
                      from + face[2]);
    }

    return true;
}


//==============================================================================
// 3.  CHANGING ONE
//==============================================================================

/**
 * @brief Turns three numbers of a mesh about x, then y, then z, and moves them.
 *
 * @param[in,out] _values  the numbers.
 * @param[in]     _by      each turn's cosine and sine.
 * @param[in]     _move    how far.
 */
static
void
d_internal_mesh3d_turned(
    float           _values[3],
    double          _by[3][2],
    struct dj_vec3d _move
)
{
    double p[3] =
        { (double)_values[0], (double)_values[1], (double)_values[2] };

    for (size_t axis = 0u; axis < 3u; ++axis)
    {
        const size_t u = (axis + 1u) % 3u;
        const size_t v = (axis + 2u) % 3u;
        const double a = p[u];
        const double b = p[v];

        p[u] = (a * _by[axis][0]) - (b * _by[axis][1]);
        p[v] = (a * _by[axis][1]) + (b * _by[axis][0]);
    }

    _values[0] = (float)(p[0] + _move.x);
    _values[1] = (float)(p[1] + _move.y);
    _values[2] = (float)(p[2] + _move.z);

    return;
}

/*
d_mesh3d_place
  The points and the ways out.
*/
void
d_mesh3d_place(
    struct dj_mesh3d* _mesh,
    uint32_t          _from,
    struct dj_vec3d   _turn,
    struct dj_vec3d   _at
)
{
    double by[3][2] =
        { { cos(_turn.x * PI / 180.0), sin(_turn.x * PI / 180.0) },
          { cos(_turn.y * PI / 180.0), sin(_turn.y * PI / 180.0) },
          { cos(_turn.z * PI / 180.0), sin(_turn.z * PI / 180.0) } };

    for (uint32_t at = _from; at < _mesh->point_count; ++at)
    {
        d_internal_mesh3d_turned(&_mesh->points[(size_t)at * 3u],
                                 by,
                                 _at);
        d_internal_mesh3d_turned(&_mesh->normals[(size_t)at * 3u],
                                 by,
                                 d_vec3d_make(0.0,
                                              0.0,
                                              0.0));
    }

    return;
}

/*
d_mesh3d_shaded
  As many as there is room for points.
*/
bool
d_mesh3d_shaded(
    struct dj_mesh3d* _mesh
)
{
    uint32_t room = 0u;

    if ( (!_mesh->shades) &&
         (_mesh->point_room > 0u) )
    {
        if (!d_render_internal_room((void**)&_mesh->shades,
                                    &room,
                                    _mesh->point_room,
                                    sizeof(float)))
        {
            return false;
        }

        for (uint32_t at = 0u; at < _mesh->point_count; ++at)
        {
            _mesh->shades[at] = 0.0f;
        }
    }

    return (_mesh->shades != NULL);
}

/*
d_mesh3d_smooth
  What they say added up, each by its size.
*/
bool
d_mesh3d_smooth(
    struct dj_mesh3d* _mesh
)
{
    struct dj_vec3d* sums = NULL;
    uint32_t         room = 0u;

    if (!d_render_internal_room((void**)&sums,
                                &room,
                                _mesh->point_count,
                                sizeof(struct dj_vec3d)))
    {
        return false;
    }

    for (uint32_t at = 0u; at < _mesh->point_count; ++at)
    {
        sums[at] = d_vec3d_make(0.0,
                                0.0,
                                0.0);
    }

    // a larger face says more of it
    for (uint32_t at = 0u; at < _mesh->face_count; ++at)
    {
        const uint32_t*       face = &_mesh->faces[(size_t)at * 3u];
        const struct dj_vec3d a    = d_mesh3d_at(_mesh,
                                                 face[0]);
        const struct dj_vec3d out  = d_vec3d_cross(d_vec3d_sub(d_mesh3d_at(
                                                                   _mesh,
                                                                   face[1]),
                                                               a),
                                                   d_vec3d_sub(d_mesh3d_at(
                                                                   _mesh,
                                                                   face[2]),
                                                               a));

        for (size_t each = 0u; each < 3u; ++each)
        {
            sums[face[each]] = d_vec3d_add(sums[face[each]],
                                           out);
        }
    }

    for (uint32_t at = 0u; at < _mesh->point_count; ++at)
    {
        const struct dj_vec3d out    = d_vec3d_unit(sums[at]);
        float*                normal = &_mesh->normals[(size_t)at * 3u];

        normal[0] = (float)out.x;
        normal[1] = (float)out.y;
        normal[2] = (float)out.z;
    }

    free(sums);

    return true;
}

/*
d_mesh3d_is_sound
  Number by number.
*/
bool
d_mesh3d_is_sound(
    const struct dj_mesh3d* _mesh
)
{
    const size_t count = (size_t)_mesh->point_count * 3u;

    for (size_t at = 0u; at < count; ++at)
    {
        // not a number is not less than anything
        if (!(fabs((double)_mesh->points[at]) < 1e12))
        {
            return false;
        }
    }

    return (_mesh->face_count > 0u);
}

/*
d_mesh3d_bounds
  Point by point.
*/
void
d_mesh3d_bounds(
    const struct dj_mesh3d* _mesh,
    struct dj_vec3d*        _low,
    struct dj_vec3d*        _high
)
{
    for (uint32_t at = 0u; at < _mesh->point_count; ++at)
    {
        const struct dj_vec3d p = d_mesh3d_at(_mesh,
                                              at);

        _low->x  = (p.x < _low->x) ? p.x : _low->x;
        _low->y  = (p.y < _low->y) ? p.y : _low->y;
        _low->z  = (p.z < _low->z) ? p.z : _low->z;
        _high->x = (p.x > _high->x) ? p.x : _high->x;
        _high->y = (p.y > _high->y) ? p.y : _high->y;
        _high->z = (p.z > _high->z) ? p.z : _high->z;
    }

    return;
}
