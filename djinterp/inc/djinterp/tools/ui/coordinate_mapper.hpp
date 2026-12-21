/*******************************************************************************
* djinterp [tools]                                         coordinate_mapper.hpp
*
*   The runtime bridge between the configuration's DCoordinateSystem enum and
* the compile-time maths coordinate systems.  The lens layer is chosen at
* runtime, but the maths systems (cartesian / cylindrical / spherical) are
* compile-time types; this header wraps each one behind a small polymorphic
* interface so a lens can place a point without knowing, at compile time, which
* system the user picked.  Each mapper forwards to its system's to_cartesian.
*
*   The maths `polar` system is two-dimensional, so the ui `polar` choice maps
* to the maths `cylindrical` system — polar in the xy-plane with a height z —
* which is its natural three-dimensional form for a scene.
*
* HOW TO USE
* ----------
*   make_coordinate_mapper(system) gives the mapper for a DCoordinateSystem
* chosen at run time; its to_cartesian turns a point in that system's
* coordinates into a render position. cartesian passes points through, polar
* takes (rho, phi, z) through the math library's cylindrical system, and
* spherical takes (r, theta, phi). A lens makes one from its config's
* layout.coords.
*
* OPTIONS
* -------
*   The DCoordinateSystem: cartesian, polar or spherical (types.hpp).
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++17 the file is empty rather
* than an error (D_ENV_LANG_IS_CPP17_OR_HIGHER), as every header of
* djinterp::ui's is, though the module's own floor is C++11: the FLOOR note
* below says why.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/tools/ui/coordinate_mapper.hpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.06.18
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_TOOLS_UI_COORDINATE_MAPPER_HPP
#define DJINTERP_TOOLS_UI_COORDINATE_MAPPER_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (README
// rule 5); its module's floor is C++11, but math/geometry/geometry_common.hpp,
// which it reaches, needs C++17. The owner's ruling: compile at every level
// first; port down only where something needs it.
#include "../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <memory>  // std::unique_ptr
// djinterp
//   the maths coordinate systems live in djinterp::math after the maths->math
//   namespace unification; adjust this path to your tree.
#include "../../modules/math/cpp/coordinate/coordinate.hpp"  // cylindrical,
                                                             // spherical
#include "./types.hpp"               // DCoordinateSystem, DScalar

NS_DJINTERP
NS_UI

// DCoordinateMapper
//   class: the abstract bridge.  to_cartesian converts a point given in some
// coordinate system's coordinates into a Cartesian render position; the third
// component is the system's height / out-of-plane coordinate where one exists.
class DCoordinateMapper
{
public:
    virtual
    ~DCoordinateMapper() = default;

    /**
     * @brief Maps a point in the system's coordinates to a Cartesian render
     *        position.
     *
     * @param[in] _coords  the point, in the system's coordinates.
     * @return the position.
     */
    D_NODISCARD virtual
    DVec<3, DScalar> to_cartesian(
        const DVec<3, DScalar>& _coords
    ) const = 0;

    /**
     * @brief Says which coordinate system the mapper's is.
     *
     * @return the system.
     */
    D_NODISCARD virtual
    DCoordinateSystem system() const noexcept = 0;
};

// DCartesianMapper
//   class: the identity bridge; coordinates are already Cartesian.
class DCartesianMapper final : public DCoordinateMapper
{
public:
    /**
     * @brief Maps Cartesian coordinates as they are (DCoordinateMapper).
     *
     * @param[in] _coords  the point, in the system's coordinates.
     * @return the position.
     */
    D_NODISCARD
    DVec<3, DScalar> to_cartesian(
        const DVec<3, DScalar>& _coords
    ) const override
    {
        return _coords;
    }

    /**
     * @brief Says the mapper's system: Cartesian (DCoordinateMapper).
     *
     * @return the system.
     */
    D_NODISCARD
    DCoordinateSystem system() const noexcept override
    {
        return DCoordinateSystem::cartesian;
    }
};

// DPolarMapper
//   class: bridges (rho, phi, z) through the maths cylindrical system.
class DPolarMapper final : public DCoordinateMapper
{
public:
    /**
     * @brief Maps cylindrical coordinates, the maths system's, to Cartesian
     *        (DCoordinateMapper).
     *
     * @param[in] _coords  the point, in the system's coordinates.
     * @return the position.
     */
    D_NODISCARD
    DVec<3, DScalar> to_cartesian(
        const DVec<3, DScalar>& _coords
    ) const override
    {
        return DVec<3, DScalar>::from_array(
            math::cylindrical<DScalar>::to_cartesian(to_point(_coords)));
    }

    /**
     * @brief Says the mapper's system: polar (DCoordinateMapper).
     *
     * @return the system.
     */
    D_NODISCARD
    DCoordinateSystem system() const noexcept override
    {
        return DCoordinateSystem::polar;
    }
};

// DSphericalMapper
//   class: bridges (r, theta, phi) through the maths spherical system.
class DSphericalMapper final : public DCoordinateMapper
{
public:
    /**
     * @brief Maps spherical coordinates, the maths system's, to Cartesian
     *        (DCoordinateMapper).
     *
     * @param[in] _coords  the point, in the system's coordinates.
     * @return the position.
     */
    D_NODISCARD
    DVec<3, DScalar> to_cartesian(
        const DVec<3, DScalar>& _coords
    ) const override
    {
        return DVec<3, DScalar>::from_array(
            math::spherical<DScalar>::to_cartesian(to_point(_coords)));
    }

    /**
     * @brief Says the mapper's system: spherical (DCoordinateMapper).
     *
     * @return the system.
     */
    D_NODISCARD
    DCoordinateSystem system() const noexcept override
    {
        return DCoordinateSystem::spherical;
    }
};

/**
 * @brief Makes the mapper for a coordinate system chosen at run time.
 *
 * @param[in] _system  the system.
 * @return the mapper, owned by the caller: Cartesian for any system with no
 *         mapper of its own.
 */
D_NODISCARD inline
std::unique_ptr<DCoordinateMapper>
make_coordinate_mapper(
    DCoordinateSystem _system
)
{
    // the mapper the system has; Cartesian's for any other
    switch (_system)
    {
        case DCoordinateSystem::polar:
            return std::unique_ptr<DCoordinateMapper>(new DPolarMapper());

        case DCoordinateSystem::spherical:
            return std::unique_ptr<DCoordinateMapper>(new DSphericalMapper());

        case DCoordinateSystem::cartesian:
        default:
            return std::unique_ptr<DCoordinateMapper>(new DCartesianMapper());
    }
}

NS_END  // ui
NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_TOOLS_UI_COORDINATE_MAPPER_HPP
