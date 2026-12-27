/*******************************************************************************
* djinterp [render]                                                  point2d.hpp
*
* A point of the plane, or a way in it, as a value with operators.
*   A DPoint2D is a dj_point2d with nothing added, so either is given where the
* other is asked for. What the render2d faces give of a place or of a size is
* one.
*
* HOW TO USE
* ----------
*     const DPoint2D middle = scene.origin() + (scene.size() * 0.5);
*     const DPoint2D way    = (tip - middle).unit();
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++11 it is empty.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/render/cpp/point2d.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  POINTS
    ------
    1.  The type
         1.  DPoint2D
*/

#ifndef DJINTERP_RENDER_POINT2D_HPP
#define DJINTERP_RENDER_POINT2D_HPP 1

// a CPP11 module: below its floor this file is empty, rather than an error
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../../../cpp/djinterp.hpp"  // framework root
#include "../c/affine2d.h"            // dj_point2d
// std
#include <cmath>        // std::sqrt
#include <type_traits>  // std::enable_if, std::is_convertible
#include <utility>      // std::declval


NS_DJINTERP
namespace render2d
{
namespace internal
{

    // first_t
    //   type: what a type that is read by number gives for its first.
    template<typename _Type> using first_t =
        decltype(std::declval<const _Type&>()[0]);

    // is_number_t
    //   type: true or false as a type: whether what a type gives can be a
    // double.
    template<typename _Type> using is_number_t =
        std::is_convertible<first_t<_Type>, double>;

    // if_numbered_t
    //   type: void for a type whose numbers can be doubles, as a vector's can,
    // and none for any other. An array is such a type, and a pointer is not.
    template<typename _Type> using if_numbered_t =
        typename std::enable_if< ( (is_number_t<_Type>::value) &&
                                   (!std::is_pointer<_Type>::value) )>::type;

}  // namespace internal


//==============================================================================
// 1.  POINTS
//==============================================================================

// 1.1    The type
//------------------------------------------------------------------------------
// 1.1.1
// DPoint2D
//   struct: two numbers: x across and y down, or, of a size, how wide and how
// high.
struct DPoint2D : public ::dj_point2d
{
    /**
     * @brief Makes the origin.
     */
    D_CONSTEXPR
    DPoint2D() D_NOEXCEPT
        : ::dj_point2d{ 0.0, 0.0 }
    {}

    /**
     * @brief Makes a point.
     *
     * @param[in] _x  across.
     * @param[in] _y  down.
     */
    D_CONSTEXPR
    DPoint2D(
        double _x,
        double _y
    ) D_NOEXCEPT
        : ::dj_point2d{ _x, _y }
    {}

    /**
     * @brief Takes the C face's.
     *
     * @param[in] _of  it.
     */
    D_CONSTEXPR
    DPoint2D(
        const ::dj_point2d& _of
    ) D_NOEXCEPT
        : ::dj_point2d(_of)
    {}

    /**
     * @brief Takes any pair that is read by number, as the vectors of
     *        djinterp's linear algebra are.
     *
     * @param[in] _pair  the pair: its first across, its second down.
     */
    template<typename _Pair,
             typename = internal::if_numbered_t<_Pair>>
    D_CONSTEXPR explicit
    DPoint2D(
        const _Pair& _pair
    )
        : ::dj_point2d{ static_cast<double>(_pair[0]),
                        static_cast<double>(_pair[1]) }
    {}

    /**
     * @brief One of its numbers.
     *
     * @param[in] _at  which.
     * @return x for 0, y for 1.
     */
    D_NODISCARD
    D_CONSTEXPR
    double operator[](
        int _at
    ) const D_NOEXCEPT
    {
        return (_at == 0) ? x : y;
    }

    /**
     * @brief One of its numbers, to be written.
     *
     * @param[in] _at  which.
     * @return x for 0, y for 1.
     */
    D_NODISCARD
    D_CONSTEXPR_CPP14
    double& operator[](
        int _at
    ) D_NOEXCEPT
    {
        return (_at == 0) ? x : y;
    }

    /**
     * @brief Moves it.
     *
     * @param[in] _by  how far.
     * @return this point.
     */
    D_CONSTEXPR_CPP14
    DPoint2D& operator+=(
        const DPoint2D& _by
    ) D_NOEXCEPT
    {
        x += _by.x;
        y += _by.y;

        return *this;
    }

    /**
     * @brief Moves it back.
     *
     * @param[in] _by  how far.
     * @return this point.
     */
    D_CONSTEXPR_CPP14
    DPoint2D& operator-=(
        const DPoint2D& _by
    ) D_NOEXCEPT
    {
        x -= _by.x;
        y -= _by.y;

        return *this;
    }

    /**
     * @brief Makes it so many times as long.
     *
     * @param[in] _by  how many times.
     * @return this point.
     */
    D_CONSTEXPR_CPP14
    DPoint2D& operator*=(
        double _by
    ) D_NOEXCEPT
    {
        x *= _by;
        y *= _by;

        return *this;
    }

    /**
     * @brief Makes it so many times as short.
     *
     * @param[in] _by  how many times.
     * @return this point.
     */
    D_CONSTEXPR_CPP14
    DPoint2D& operator/=(
        double _by
    ) D_NOEXCEPT
    {
        x /= _by;
        y /= _by;

        return *this;
    }

    /**
     * @brief How far two ways go together.
     *
     * @param[in] _other  the other.
     * @return 0 for two that are square to each other.
     */
    D_NODISCARD
    D_CONSTEXPR
    double dot(
        const DPoint2D& _other
    ) const D_NOEXCEPT
    {
        return ( (x * _other.x) + (y * _other.y) );
    }

    /**
     * @brief How long it is.
     *
     * @return it: for the way between two points, how far apart they are.
     */
    D_NODISCARD
    double length() const D_NOEXCEPT
    {
        return std::sqrt(dot(*this));
    }

    /**
     * @brief The same way, 1 long.
     *
     * @return it; one of no length as it is.
     */
    D_NODISCARD
    DPoint2D unit() const D_NOEXCEPT
    {
        const double size = length();

        return (size > 0.0) ? DPoint2D(x / size,
                                       y / size) : *this;
    }
};

static_assert(sizeof(DPoint2D) == sizeof( ::dj_point2d),
              "a DPoint2D is the C struct and adds nothing to it");

// 1.2    Sums
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief One and another.
 *
 * @param[in] _a  one.
 * @param[in] _b  the other.
 * @return their sum.
 */
D_NODISCARD D_CONSTEXPR
DPoint2D
operator+(
    const DPoint2D& _a,
    const DPoint2D& _b
) D_NOEXCEPT
{
    return DPoint2D(_a.x + _b.x,
                    _a.y + _b.y);
}

// 1.2.2
/**
 * @brief The way from one point to another.
 *
 * @param[in] _a  where to.
 * @param[in] _b  where from.
 * @return it.
 */
D_NODISCARD D_CONSTEXPR
DPoint2D
operator-(
    const DPoint2D& _a,
    const DPoint2D& _b
) D_NOEXCEPT
{
    return DPoint2D(_a.x - _b.x,
                    _a.y - _b.y);
}

/**
 * @brief The way back.
 *
 * @param[in] _a  the way.
 * @return it.
 */
D_NODISCARD D_CONSTEXPR
DPoint2D
operator-(
    const DPoint2D& _a
) D_NOEXCEPT
{
    return DPoint2D(-_a.x,
                    -_a.y);
}

// 1.2.3
/**
 * @brief A way so many times as long.
 *
 * @param[in] _a   the way.
 * @param[in] _by  how many times.
 * @return it.
 */
D_NODISCARD D_CONSTEXPR
DPoint2D
operator*(
    const DPoint2D& _a,
    double          _by
) D_NOEXCEPT
{
    return DPoint2D(_a.x * _by,
                    _a.y * _by);
}

/**
 * @brief A way so many times as long.
 *
 * @param[in] _by  how many times.
 * @param[in] _a   the way.
 * @return it.
 */
D_NODISCARD D_CONSTEXPR
DPoint2D
operator*(
    double          _by,
    const DPoint2D& _a
) D_NOEXCEPT
{
    return DPoint2D(_a.x * _by,
                    _a.y * _by);
}

// 1.2.4
/**
 * @brief A way so many times as short.
 *
 * @param[in] _a   the way.
 * @param[in] _by  how many times.
 * @return it.
 */
D_NODISCARD D_CONSTEXPR
DPoint2D
operator/(
    const DPoint2D& _a,
    double          _by
) D_NOEXCEPT
{
    return DPoint2D(_a.x / _by,
                    _a.y / _by);
}

// 1.3    Alike
//------------------------------------------------------------------------------
// 1.3.1
/**
 * @brief Whether two points are the same, number for number.
 *
 * @param[in] _a  one.
 * @param[in] _b  the other.
 * @return `true` if so.
 */
D_NODISCARD D_CONSTEXPR
bool
operator==(
    const DPoint2D& _a,
    const DPoint2D& _b
) D_NOEXCEPT
{
    return ( (_a.x == _b.x) &&
             (_a.y == _b.y) );
}

// 1.3.2
/**
 * @brief Whether two points are apart.
 *
 * @param[in] _a  one.
 * @param[in] _b  the other.
 * @return `true` if so.
 */
D_NODISCARD D_CONSTEXPR
bool
operator!=(
    const DPoint2D& _a,
    const DPoint2D& _b
) D_NOEXCEPT
{
    return !(_a == _b);
}

}  // namespace render2d
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_RENDER_POINT2D_HPP
