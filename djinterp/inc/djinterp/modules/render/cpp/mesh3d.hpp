/*******************************************************************************
* djinterp [render]                                                   mesh3d.hpp
*
* A solid as faces, as a value: c/mesh3d.h's.
*   A DMesh3D is a dj_mesh3d that frees and copies itself. Memory that runs out
* does not throw: what did not fit is not there, and sound() says of a mesh with
* nothing in it that no picture can be made of it.
*
* HOW TO USE
* ----------
*     DMesh3D cone = DMesh3D::cone(0.6, 0.0, 1.2);
*
*     cone.add(DMesh3D::ball(0.2).place(DVec3D(), DVec3D(0.0, 0.8, 0.0)));
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++11 it is empty; what uses it
* links the module's C side.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/render/cpp/mesh3d.hpp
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
         1.  DMesh3D
*/

#ifndef DJINTERP_RENDER_MESH3D_HPP
#define DJINTERP_RENDER_MESH3D_HPP 1

// a CPP11 module: below its floor this file is empty, rather than an error
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../../../cpp/djinterp.hpp"  // framework root
#include "../c/mesh3d.h"              // dj_mesh3d
#include "./vec3d.hpp"                // DVec3D
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint32_t
// std
#include <cstddef>  // std::size_t
#include <utility>  // std::swap
#include <vector>   // std::vector


NS_DJINTERP
namespace render3d
{


//==============================================================================
// 1.  MESHES
//==============================================================================

// 1.1    The type
//------------------------------------------------------------------------------
// 1.1.1
// DMesh3D
//   class: points, each with the way out of the solid there, and faces: the C
// one's, freed when it goes.
class DMesh3D : public ::dj_mesh3d
{
public:
    /**
     * @brief Makes a mesh of nothing, which holds no memory.
     */
    DMesh3D() D_NOEXCEPT
    {
        ::d_mesh3d_init(this);
    }

    /**
     * @brief Copies a mesh.
     *
     * @param[in] _other  the other. Without memory the copy is empty.
     */
    DMesh3D(
        const DMesh3D& _other
    )
        : ::dj_mesh3d()
    {
        (void)::d_mesh3d_copy(this,
                              &_other);
    }

    /**
     * @brief Takes the memory of another mesh, leaving it empty.
     *
     * @param[in,out] _other  the other.
     */
    DMesh3D(
        DMesh3D&& _other
    ) D_NOEXCEPT
    {
        ::d_mesh3d_init(this);
        swap(_other);
    }

    /**
     * @brief Frees the mesh.
     */
    ~DMesh3D()
    {
        ::d_mesh3d_release(this);
    }

    /**
     * @brief Takes another mesh: a copy of it, or, where it is given up, the
     *        mesh itself.
     *
     * @param[in] _other  the other.
     * @return this mesh.
     */
    DMesh3D& operator=(
        DMesh3D _other
    ) D_NOEXCEPT
    {
        swap(_other);

        return *this;
    }

    /**
     * @brief Exchanges two meshes.
     *
     * @param[in,out] _other  the other.
     */
    void swap(
        DMesh3D& _other
    ) D_NOEXCEPT
    {
        std::swap(static_cast< ::dj_mesh3d&>(*this),
                  static_cast< ::dj_mesh3d&>(_other));

        return;
    }

    // ---- the solids there are, about the origin
    // ------------------------------

    /**
     * @brief A box.
     *
     * @param[in] _size  how large it is, along each axis.
     * @return it, its edges sharp.
     */
    D_NODISCARD
    static DMesh3D box(
        const ::dj_vec3d& _size
    )
    {
        DMesh3D made;

        (void)::d_mesh3d_add_box(&made,
                                 _size);

        return made;
    }

    /**
     * @brief A ball.
     *
     * @param[in] _radius  its radius.
     * @param[in] _steps   how many faces there are round it.
     * @return it.
     */
    D_NODISCARD
    static DMesh3D ball(
        double           _radius,
        re_std::uint32_t _steps  = 24u
    )
    {
        DMesh3D made;

        (void)::d_mesh3d_add_ball(&made,
                                  _radius,
                                  _steps);

        return made;
    }

    /**
     * @brief What is round about y and has a radius at its foot and one at its
     *        top.
     *
     * @param[in] _foot    the radius at its foot.
     * @param[in] _top     the radius at its top.
     * @param[in] _height  how high it is.
     * @param[in] _steps   how many faces there are round it.
     * @return a cylinder where they are alike, a cone where one is 0.
     */
    D_NODISCARD
    static DMesh3D cone(
        double           _foot,
        double           _top,
        double           _height,
        re_std::uint32_t _steps  = 48u
    )
    {
        DMesh3D made;

        (void)::d_mesh3d_add_cone(&made,
                                  _foot,
                                  _top,
                                  _height,
                                  _steps);

        return made;
    }

    /**
     * @brief A ring that lies flat.
     *
     * @param[in] _radius  how far its middle line is from the origin.
     * @param[in] _thick   the radius of the ring itself.
     * @param[in] _steps   how many faces there are along it.
     * @return it.
     */
    D_NODISCARD
    static DMesh3D ring(
        double           _radius,
        double           _thick,
        re_std::uint32_t _steps  = 64u
    )
    {
        DMesh3D made;

        (void)::d_mesh3d_add_ring(&made,
                                  _radius,
                                  _thick,
                                  _steps);

        return made;
    }

    /**
     * @brief A round line through some points.
     *
     * @param[in] _points  the points.
     * @param[in] _thick   its radius.
     * @param[in] _steps   how many faces there are round it.
     * @return it.
     */
    D_NODISCARD
    static DMesh3D tube(
        const std::vector<DVec3D>& _points,
        double                     _thick,
        re_std::uint32_t           _steps  = 10u
    )
    {
        DMesh3D made;

        (void)::d_mesh3d_add_tube(&made,
                                  _points.data(),
                                  static_cast<re_std::uint32_t>(_points.size()),
                                  _thick,
                                  _steps);

        return made;
    }

    /**
     * @brief Flat faces, three points each. A number that is no point's leaves
     *        the face out.
     *
     * @param[in] _points  the points.
     * @param[in] _faces   three of their numbers for each.
     * @return it.
     */
    D_NODISCARD
    static DMesh3D of(
        const std::vector<DVec3D>&           _points,
        const std::vector<re_std::uint32_t>& _faces
    )
    {
        DMesh3D made;

        (void)::d_mesh3d_add_faces(
                    &made,
                    _points.data(),
                    static_cast<re_std::uint32_t>(_points.size()),
                    _faces.data(),
                    static_cast<re_std::uint32_t>(_faces.size() / 3u));

        return made;
    }

    // ---- changing it --------------------------------------------------------

    /**
     * @brief Adds another's points and faces.
     *
     * @param[in] _other  the other.
     * @return this mesh.
     */
    DMesh3D& add(
        const ::dj_mesh3d& _other
    )
    {
        (void)::d_mesh3d_add(this,
                             &_other);

        return *this;
    }

    /**
     * @brief Turns the mesh, and then moves it.
     *
     * @param[in] _turn  in degrees about x, then y, then z.
     * @param[in] _at    where its origin goes.
     * @return this mesh.
     */
    DMesh3D& place(
        const ::dj_vec3d& _turn,
        const ::dj_vec3d& _at
    ) D_NOEXCEPT
    {
        ::d_mesh3d_place(this,
                         0u,
                         _turn,
                         _at);

        return *this;
    }

    /**
     * @brief Gives every point the way out of the faces about it, for a mesh
     *        with no sharp edge.
     *
     * @return this mesh.
     */
    DMesh3D& smooth()
    {
        (void)::d_mesh3d_smooth(this);

        return *this;
    }

    // ---- asking it ----------------------------------------------------------

    /**
     * @brief Where a point is.
     *
     * @param[in] _point  which; there is one such.
     * @return the point.
     */
    D_NODISCARD
    DVec3D at(
        re_std::uint32_t _point
    ) const D_NOEXCEPT
    {
        return DVec3D(::d_mesh3d_at(this,
                                    _point));
    }

    /**
     * @brief The way out of the solid at a point.
     *
     * @param[in] _point  which; there is one such.
     * @return it.
     */
    D_NODISCARD
    DVec3D normal(
        re_std::uint32_t _point
    ) const D_NOEXCEPT
    {
        const float* const way =
            &normals[static_cast<std::size_t>(_point) * 3u];

        return DVec3D(way[0],
                      way[1],
                      way[2]);
    }

    /**
     * @brief The numbers of the three points of a face.
     *
     * @param[in] _at  which; there is one such.
     * @return the first of them.
     */
    D_NODISCARD
    const ::uint32_t* face(
        re_std::uint32_t _at
    ) const D_NOEXCEPT
    {
        return &faces[static_cast<std::size_t>(_at) * 3u];
    }

    /**
     * @brief Whether a picture can be made of it: it has a face, and every
     *        point of it is somewhere.
     *
     * @return `true` if so.
     */
    D_NODISCARD
    bool sound() const D_NOEXCEPT
    {
        return ::d_mesh3d_is_sound(this);
    }
};

static_assert(sizeof(DMesh3D) == sizeof( ::dj_mesh3d),
              "a DMesh3D is the C struct and adds nothing to it");

}  // namespace render3d
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_RENDER_MESH3D_HPP
