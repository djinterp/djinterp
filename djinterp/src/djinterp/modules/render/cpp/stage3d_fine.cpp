/*******************************************************************************
* djinterp [render]                                             stage3d_fine.cpp
*
*   A stage drawn by the module's 3D renderer (c/stage3d_fine.h): lit from over
* the reader's left shoulder however it is turned, on a floor that shows only
* the shadows that fall on it.
*   What the renderer needs of a stage is worked out once, when something of it
* is first drawn, on whichever thread that is. C calls these functions, so
* nothing is thrown out of them.
*
*
* requires:  C++17 <--> C++26
* path:      /src/djinterp/modules/render/cpp/stage3d_fine.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/render/c/stage3d_fine.h"  // corresponding header
#include "../../../../../inc/djinterp/env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER  // the renderer's floor
// std
#include <algorithm>  // std::copy, std::max
#include <cmath>      // std::cos, std::hypot, std::sin
#include <cstddef>    // std::size_t
#include <mutex>      // std::call_once, std::once_flag
#include <new>        // std::nothrow
#include <vector>     // std::vector
// djinterp
#include "../../../../../inc/djinterp/c/util/color/color_mix.h"  // d_color_rgba_u8_to_linear
#include "../../../../../inc/djinterp/modules/render/cpp/render3d.hpp"  // the renderer
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint8_t, uint32_t


namespace
{

namespace r3d = ::djinterp::render3d;

// DVec, DShape
//   types: a point as the renderer has one, and a mesh.
using DVec   = ::djinterp::math::linalg::vector<double, 3>;
using DShape = r3d::DDrawable<double>;

// PIXELS_MOST
//   constant: up to how many pixels a picture is drawn at twice its size, for
// its edges to be smooth.
constexpr std::size_t PIXELS_MOST = 1600000u;


//==============================================================================
// 1.  A STAGE AS THE RENDERER HAS ONE
//==============================================================================

// DKept
//   struct: what is worked out of a stage, once, when something is first
// drawn: a stage may be asked only where its points are.
struct DKept
{
    std::vector<DShape>                   m_things;
    std::vector<DShape>                   m_picked;
    std::vector<DShape>                   m_floor;
    r3d::DImage                           m_ramp;
    r3d::camera<double>                   m_view;
    r3d::DLightRig<double>                m_rig;
    std::vector<r3d::DShadowMap<double> > m_shadows;
    std::once_flag                        m_made;
};

/**
 * @brief A point as the renderer has one.
 *
 * @param[in] _point  the point.
 * @return it.
 */
DVec
point_of(
    const ::dj_vec3d& _point
)
{
    return DVec(_point.x,
                _point.y,
                _point.z);
}

/**
 * @brief The light that is from everywhere: more from above than below.
 *
 * @return it.
 */
const r3d::DRoom<double>&
room()
{
    static const r3d::DRoom<double> made = r3d::room_from<double>(
        [](const DVec& _way)
        {
            const double up = (_way[1] + 1.0) / 2.0;

            return DVec(0.17 + (0.27 * up),
                        0.17 + (0.28 * up),
                        0.18 + (0.31 * up));
        });

    return made;
}

/**
 * @brief The lamps, where they are as the reader sees it.
 *
 * @param[in] _yaw   how far round the reader is.
 * @param[in] _fine  whether shadows are soft.
 * @return them, and the light of the room.
 */
r3d::DLightRig<double>
rig_for(
    double _yaw,
    bool   _fine
)
{
    const DVec right(std::cos(_yaw),
                     0.0,
                     -std::sin(_yaw));
    const DVec back(std::sin(_yaw),
                    0.0,
                    std::cos(_yaw));
    const auto seen = [&](double _x, double _y, double _z)
    {
        return (right * _x) + DVec(0.0,
                                   _y,
                                   0.0) + (back * _z);
    };

    return r3d::make_light_rig(r3d::DLamp<double>(seen(-0.55,
                                                       1.15,
                                                       0.75),
                                                  DVec(0.60,
                                                       0.585,
                                                       0.56),
                                                  0.10),
                               r3d::DLamp<double>(seen(0.9,
                                                       0.25,
                                                       0.6),
                                                  DVec(0.07,
                                                       0.075,
                                                       0.09),
                                                  0.30),
                               r3d::DLamp<double>(seen(0.35,
                                                       0.5,
                                                       -1.0),
                                                  DVec(0.12,
                                                       0.12,
                                                       0.13),
                                                  0.20),
                               room(),
                               (_fine) ? 6u : 1u);
}

/**
 * @brief A part of a stage as the renderer has a mesh.
 *
 * @param[in] _part  the part.
 * @param[in] _ramp  the stage's colours, which outlive the mesh.
 * @return the mesh.
 */
DShape
thing_of(
    const ::dj_stage3d_part& _part,
    const r3d::DImage&       _ramp
)
{
    const ::dj_mesh3d&    mesh  = _part.mesh;
    const std::size_t     count =
        static_cast<std::size_t>(mesh.point_count) * 3u;
    const std::size_t     ends  =
        static_cast<std::size_t>(mesh.face_count) * 3u;
    const ::dj_color_rgba light =
        ::d_color_rgba_u8_to_linear(_part.surface.color);
    DShape                made;

    made.m_positions.assign(mesh.points,
                            mesh.points + count);
    made.m_normals.assign(mesh.normals,
                          mesh.normals + count);
    made.m_indices.assign(mesh.faces,
                          mesh.faces + ends);
    made.m_surface.m_color     = DVec(light.r,
                                      light.g,
                                      light.b);
    made.m_surface.m_lit       = _part.surface.lit;
    made.m_surface.m_roughness = _part.surface.roughness;
    made.m_surface.m_specular  = _part.surface.specular;
    made.m_surface.m_opacity   = _part.surface.opacity;
    made.m_surface.m_overlay   = _part.surface.over;

    if ( (mesh.shades != nullptr) &&
         (!_ramp.m_pixels.empty()) )
    {
        made.m_surface.m_map = &_ramp;

        for (std::size_t at = 0u; at < mesh.point_count; ++at)
        {
            made.m_uvs.push_back(mesh.shades[at]);
            made.m_uvs.push_back(0.5f);
        }
    }

    return made;
}

/**
 * @brief A stage's colours, side by side.
 *
 * @param[in] _stage  the stage.
 * @return an image one pixel high; one of no pixels where it has none.
 */
r3d::DImage
ramp_of(
    const ::dj_stage3d& _stage
)
{
    r3d::DImage made;

    if (_stage.ramp != nullptr)
    {
        made = r3d::make_image(D_STAGE3D_RAMP,
                               1u);

        for (std::size_t at = 0u; at < D_STAGE3D_RAMP; ++at)
        {
            made.m_pixels[at * 4u]        = _stage.ramp[at].r;
            made.m_pixels[(at * 4u) + 1u] = _stage.ramp[at].g;
            made.m_pixels[(at * 4u) + 2u] = _stage.ramp[at].b;
            made.m_pixels[(at * 4u) + 3u] = 255u;
        }
    }

    return made;
}

/**
 * @brief What the things stand on, as far as a shadow of theirs can fall. It is
 *        of tiles: one that reaches behind the reader is left out, and it
 *        alone.
 *
 * @param[in] _low   the low corner of what is there.
 * @param[in] _high  its high corner.
 * @return the floor.
 */
DShape
ground(
    const DVec& _low,
    const DVec& _high
)
{
    constexpr unsigned TILES = 16u;

    const DVec   middle = (_low + _high) / 2.0;
    const double reach  =
        (std::hypot(_high[0] - _low[0],
                    _high[2] - _low[2]) / 2.0) + ((_high[1] - _low[1]) * 1.2);
    const double under  = _low[1] - (norm(_high - _low) * 1e-4);
    DShape       made;

    for (unsigned z = 0u; z <= TILES; ++z)
    {
        for (unsigned x = 0u; x <= TILES; ++x)
        {
            const double across = ((2.0 * x) / TILES) - 1.0;
            const double along  = ((2.0 * z) / TILES) - 1.0;
            const float  place[3] =
                { static_cast<float>(middle[0] + (across * reach)),
                                      static_cast<float>(under),
                                      static_cast<float>(middle[2] +
                                                         (along * reach)) };
            const float up[3] = { 0.0f, 1.0f, 0.0f };

            made.m_positions.insert(made.m_positions.end(),
                                    place,
                                    place + 3);
            made.m_normals.insert(made.m_normals.end(),
                                  up,
                                  up + 3);

            if ( (z < TILES) &&
                 (x < TILES) )
            {
                const ::uint32_t a = (z * (TILES + 1u)) + x;
                const ::uint32_t b = a + TILES + 1u;

                made.m_indices.insert(made.m_indices.end(), { a, b, b +
                                                              1u, a, b + 1u, a +
                                                              1u });
            }
        }
    }

    return made;
}

/**
 * @brief Works out what is kept of a stage.
 *
 * @param[in]  _stage  the stage, looked at.
 * @param[out] _out    receives it.
 */
void
make(
    const ::dj_stage3d& _stage,
    DKept&              _out
)
{
    const ::dj_lens3d&          lens = _stage.lens;
    r3d::DShadowOptions<double> how;

    _out.m_ramp            = ramp_of(_stage);
    _out.m_view.m_target   = point_of(lens.target);
    _out.m_view.m_distance = lens.distance;
    _out.m_view.m_yaw      = lens.yaw;
    _out.m_view.m_pitch    = lens.pitch;
    _out.m_view.m_fov_y    = lens.fov;
    _out.m_view.m_aspect   = lens.aspect;
    _out.m_view.m_z_near   = lens.least;
    _out.m_view.m_z_far    = lens.most;
    _out.m_rig             = rig_for(lens.yaw,
                                     _stage.eye.fine);
    _out.m_things.clear();
    _out.m_picked.clear();
    _out.m_floor.assign(1u,
                        ground(point_of(_stage.low),
                               point_of(_stage.high)));

    for (std::size_t at = 0u; at < _stage.count; ++at)
    {
        _out.m_things.push_back(thing_of(_stage.parts[at],
                                         _out.m_ramp));

        if (_stage.parts[at].picked)
        {
            _out.m_picked.push_back(_out.m_things.back());
        }
    }

    how.m_size     = (_stage.eye.fine) ? 512u : 256u;
    _out.m_shadows = r3d::make_shadow_maps(_out.m_things,
                                           _out.m_rig,
                                           how);

    return;
}

/**
 * @brief What is kept of a stage, made where it has not been.
 *
 * @param[in] _stage  the stage.
 * @return it.
 */
const DKept&
kept_of(
    const ::dj_stage3d& _stage
)
{
    DKept& all = *static_cast<DKept*>(_stage.kept);

    std::call_once(all.m_made, [&] { make(_stage,
                                          all); });

    return all;
}


//==============================================================================
// 2.  WHAT IT DRAWS
//==============================================================================

/**
 * @brief How much darker a pixel is than another.
 *
 * @param[in] _dark   the one.
 * @param[in] _light  the other.
 * @return how much, 0 to 1.
 */
double
darkness(
    const ::uint8_t* _dark,
    const ::uint8_t* _light
)
{
    double dark  = 0.0;
    double light = 0.0;

    for (std::size_t each = 0u; each < 3u; ++each)
    {
        dark  += r3d::decode_table()[_dark[each]];
        light += r3d::decode_table()[_light[each]];
    }

    return (light > 0.0) ? std::max(0.0,
                                    1.0 - (dark / light)) : 0.0;
}

/**
 * @brief Calls a function with what is kept of a stage, and gives false for
 *        what it throws: nothing is thrown through C.
 *
 * @tparam _Draw  what is called with a const DKept&.
 * @param[in] _stage  the stage.
 * @param[in] _draw   the function.
 * @return `true`, or `false` where it threw, or there was no memory for what is
 *         kept.
 */
template<typename _Draw>
bool
guarded(
    const ::dj_stage3d* _stage,
    _Draw               _draw
)
{
    if (_stage->kept == nullptr)
    {
        return false;
    }

    try
    {
        _draw(kept_of(*_stage));
    }
    catch (...)
    {
        return false;
    }

    return true;
}

/**
 * @brief Begins what is kept of a stage.
 *
 * @param[in] _stage  the stage.
 * @return it, for end; `nullptr` without memory.
 */
void*
begin(
    const ::dj_stage3d* _stage
)
{
    (void)_stage;

    return new (std::nothrow) DKept;
}

/**
 * @brief Frees what is kept of a stage.
 *
 * @param[in] _kept  what begin gave.
 */
void
end(
    void* _kept
)
{
    delete static_cast<DKept*>(_kept);

    return;
}

/**
 * @brief Draws the things of a stage.
 *
 * @param[in]  _stage   the stage.
 * @param[out] _out     receives the pixels, four bytes each.
 * @param[in]  _width   how many across.
 * @param[in]  _height  how many down.
 * @return `true`, or `false` without memory.
 */
bool
things(
    const ::dj_stage3d* _stage,
    ::uint8_t*          _out,
    std::size_t         _width,
    std::size_t         _height
)
{
    return guarded(_stage,
                   [&](const DKept& _all)
    {
        const bool        fine  = ( (_stage->eye.fine) &&
                                    ((_width * _height) <= PIXELS_MOST) );
        const std::size_t times = (fine) ? 2u : 1u;
        const r3d::DImage drawn = r3d::shrunk(r3d::draw(_all.m_things,
                                                        _all.m_view,
                                                        _width * times,
                                                        _height * times,
                                                        _all.m_rig,
                                                        _all.m_shadows),
                                              times);

        std::copy(drawn.m_pixels.begin(),
                  drawn.m_pixels.end(),
                  _out);
    });
}

/**
 * @brief Says how dark the shadows on the floor are: the floor with them and
 *        the same with none, and what one takes from the other.
 *
 * @param[in]  _stage   the stage.
 * @param[out] _out     receives how dark it is at each pixel, 0 to 1.
 * @param[in]  _width   how many pixels across.
 * @param[in]  _height  how many down.
 * @return `true`, or `false` without memory.
 */
bool
shadows(
    const ::dj_stage3d* _stage,
    float*              _out,
    std::size_t         _width,
    std::size_t         _height
)
{
    return guarded(_stage,
                   [&](const DKept& _all)
    {
        const r3d::DImage dark  = r3d::draw(_all.m_floor,
                                            _all.m_view,
                                            _width,
                                            _height,
                                            _all.m_rig,
                                            _all.m_shadows);
        const r3d::DImage light = r3d::draw(_all.m_floor,
                                            _all.m_view,
                                            _width,
                                            _height,
                                            _all.m_rig);

        for (std::size_t at = 0u; at < (_width * _height); ++at)
        {
            if (dark.m_pixels[(at * 4u) + 3u] > 0u)
            {
                const double shade = darkness(&dark.m_pixels[at * 4u],
                                              &light.m_pixels[at * 4u]);

                _out[at] = static_cast<float>(shade * _stage->shadow);
            }
        }
    });
}

/**
 * @brief Says which pixels the things that are picked are on.
 *
 * @param[in]  _stage   the stage.
 * @param[out] _out     receives how much of each pixel they cover, 0 to 255.
 * @param[in]  _width   how many pixels across.
 * @param[in]  _height  how many down.
 * @return `true`, or `false` without memory.
 */
bool
picked(
    const ::dj_stage3d* _stage,
    ::uint8_t*          _out,
    std::size_t         _width,
    std::size_t         _height
)
{
    return guarded(_stage,
                   [&](const DKept& _all)
    {
        const r3d::DImage mask = r3d::shrunk(r3d::draw(_all.m_picked,
                                                       _all.m_view,
                                                       _width * 2u,
                                                       _height * 2u,
                                                       _all.m_rig),
                                             2u);

        for (std::size_t at = 0u; at < (_width * _height); ++at)
        {
            _out[at] = mask.m_pixels[(at * 4u) + 3u];
        }
    });
}

}  // namespace

/*
d_stage3d_painter_fine
  The five functions above.
*/
extern "C"
const struct dj_stage3d_painter*
d_stage3d_painter_fine(void)
{
    static const ::dj_stage3d_painter FINE =
        { &begin, &things, &shadows, &picked, &end };

    return &FINE;
}


#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER
