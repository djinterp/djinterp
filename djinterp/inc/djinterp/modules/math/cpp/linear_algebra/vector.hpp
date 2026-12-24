/*******************************************************************************
* djinterp [math]                                                     vector.hpp
*
* Fixed-size column vector for the linear-algebra subframework.
*   vector<Type, N> stores its components by value in an array, and every
* operation returns a new vector rather than mutating in place, which is
* what lets them chain. A face over the C core, c/math/vector.h: for float,
* double and long double each operation is one of its kernels over the
* vector's own array, which the constant dimension unrolls; for any other
* element type, the generic path (linalg_common.hpp).
*
* VECTORS OF COMPLEX NUMBERS (S322, S354):
*   A vector of math::complex<T> adds, scales and takes dot, the bilinear
* sum of a_i b_i, as any other; vdot(a, b) is the inner product, the sum of
* conj(a_i) b_i, as Julia's dot and NumPy's vdot; norm, length and
* norm_squared are of the moduli, a T, the C core's scaled norm and sum of
* squares of the 2N parts; normalize divides by that norm, and distance is
* the norm of the difference. Angles and the fluent members that take a
* root stay refused at compile time, as no order of the complex numbers is
* a field's.
*
* TWO SPELLINGS (see linalg_common.hpp):
*   fluent      v.normalized().scaled(2.0).dot(w)
*   procedural  dot(scale(normalize(v), 2.0), w)
*
* FUNCTIONAL BRIDGE:
*   map(fn) / reduce(init, fn) mirror the functional subframework's vocabulary,
* so component-wise pipelines read the same as container pipelines:
*   v.map([](double c){ return c * c; }).sum()  ==  squared-magnitude.
*
* POINTS:
*   vector is also the geometry subframework's point type, from C++98: built
* from its components as an array, {{x, y, z}}, or (from C++11) from a
* std::array, implicitly, as the point type was before; read back into a
* std::array implicitly too (C++11); iterated with begin and end.
*
* LEVELS:
*   Everything compiles from C++98. Operations are constexpr from C++14,
* where loops may be; those that take a root are too, on the C core's
* correctly rounded constant-expression root, the C library's bit for bit.
* An angle is the library's arc-cosine at run time at every level and a
* constant expression from C++20. A vector of up to four components is
* built from them at every level, of more from C++11 (or from an array at
* every level); std::array interoperates from C++11.
*
* HOW TO USE
* ----------
*   Include it, or linalg.hpp. vector<T, N> is a value: its operators return
* new vectors, and dot, cross, norm, normalize and the rest are members and
* free functions alike.
*
* OPTIONS
* -------
*   Comparisons take a tolerance, default_tolerance<T>() by default; each
* compensated kernel has a _fast twin, chosen by name.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. It compiles at every level from ISO
* strict C++98.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/modules/math/cpp/linear_algebra/vector.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.22
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  VECTOR
    ------
    1.  vector
2.  FREE FUNCTIONS
    --------------
    1.  Operators
    2.  Procedural spellings
    3.  Vectors of complex numbers
3.  CONVENIENCE ALIASES
    -------------------
*/

#ifndef DJINTERP_MATH_LINEAR_ALGEBRA_VECTOR_HPP
#define DJINTERP_MATH_LINEAR_ALGEBRA_VECTOR_HPP 1

// std
#include <cstddef>                     // std::size_t
// djinterp
#include "../../../../cpp/djinterp.hpp" // framework root
#include "./linalg_common.hpp"         // internal::linalg_kernel,
                                       // default_tolerance
#include "../number_traits.hpp"        // number_traits
// re_std
#include "../../../../../re_std/cpp/type_traits/enable_if.hpp"      // enable_if
// is_arithmetic
#include "../../../../../re_std/cpp/type_traits/is_arithmetic.hpp"
// std, from C++11 (the level is known only once the root is in)
#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    #include <array>                   // std::array
#endif


NS_DJINTERP
NS_MATH
namespace linalg
{


//==============================================================================
// 1.  VECTOR
//==============================================================================

// 1.1    vector
//------------------------------------------------------------------------------
// vector
//   class: fixed-size column vector of N components of Type.
template<typename    Type,
         std::size_t N>
class vector
{
private:
    typedef internal::linalg_kernel<Type> kernel;

public:
    typedef Type        value_type;
    typedef std::size_t size_type;
    // the type of a tolerance: number_traits' magnitude, Type itself for a
    // real number, its real type for a complex one
    typedef typename number_traits<Type>::magnitude_type magnitude_type;
    typedef Type*       iterator;
    typedef const Type* const_iterator;
#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    typedef std::array<Type, N> array_type;
#endif

    D_STATIC_ASSERT((N > 0), "vector: dimension must be at least 1.");

    // ---- construction -----------------------------------------------------

    // default: the zero vector. An arithmetic Type's components are zero
    // made by default; any other's are set to its number_traits' zero, as a
    // math::value made by default is none, so a constant expression from
    // C++14 there.
#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    template<typename Element = Type,
             typename re_std::enable_if<
                 re_std::is_arithmetic<Element>::value,
                 int>::type = 0>
    D_CONSTEXPR
    vector() D_NOEXCEPT
        : m_data()
    {}

    template<typename Element = Type,
             typename re_std::enable_if<
                 !re_std::is_arithmetic<Element>::value,
                 int>::type = 0>
    D_CONSTEXPR_CPP14
    vector() D_NOEXCEPT
        : m_data()
    {
        kernel::fill(m_data, N, number_traits<Type>::zero());
    }
#else
    vector()
        : m_data()
    {
        // an arithmetic Type's components are zero already
        if (!re_std::is_arithmetic<Type>::value)
        {
            kernel::fill(m_data, N, number_traits<Type>::zero());
        }
    }
#endif

    // from an array of N components (every level). Not explicit: a vector is
    // the geometry subframework's point type, and a point is written as its
    // components, vector<double, 3> p = {{1, 2, 3}}, as a std::array is.
    D_CONSTEXPR_CPP14
    vector(
        const Type (&_components)[N]
    ) D_NOEXCEPT
        : m_data()
    {
        for (size_type i = 0; i < N; ++i)
        {
            m_data[i] = _components[i];
        }
    }

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    // from a std::array of N components (C++11). Not explicit: a std::array
    // was the geometry subframework's point type before C++98 was its floor,
    // and one still converts to the point a geometry function takes.
    D_CONSTEXPR_CPP14
    vector(
        const array_type& _components
    ) D_NOEXCEPT
        : m_data()
    {
        for (size_type i = 0; i < N; ++i)
        {
            m_data[i] = _components[i];
        }
    }
#endif

    // from exactly N components, each an arithmetic type or Type itself,
    // converted to Type: one to four at every level, as templates so a
    // count that is not N, or a component of any other type, removes them
    // rather than failing. Type itself lets a number type the C core does
    // not hold, a math::value, be given as its own values.
    template<typename A0>
    D_CONSTEXPR_CPP14
    vector(
        A0 _x,
        typename re_std::enable_if<
            ( (N == 1) &&
              internal::linalg_component<A0, Type>::value ),
        int>::type = 0
    ) D_NOEXCEPT
        : m_data()
    {
        m_data[0] = static_cast<Type>(_x);
    }

    template<typename A0,
             typename A1>
    D_CONSTEXPR_CPP14
    vector(
        A0 _x,
        A1 _y,
        typename re_std::enable_if<
            ( (N == 2)                                     &&
              internal::linalg_component<A0, Type>::value  &&
              internal::linalg_component<A1, Type>::value ),
        int>::type = 0
    ) D_NOEXCEPT
        : m_data()
    {
        m_data[0] = static_cast<Type>(_x);
        m_data[1] = static_cast<Type>(_y);
    }

    template<typename A0,
             typename A1,
             typename A2>
    D_CONSTEXPR_CPP14
    vector(
        A0 _x,
        A1 _y,
        A2 _z,
        typename re_std::enable_if<
            ( (N == 3)                                     &&
              internal::linalg_component<A0, Type>::value  &&
              internal::linalg_component<A1, Type>::value  &&
              internal::linalg_component<A2, Type>::value ),
        int>::type = 0
    ) D_NOEXCEPT
        : m_data()
    {
        m_data[0] = static_cast<Type>(_x);
        m_data[1] = static_cast<Type>(_y);
        m_data[2] = static_cast<Type>(_z);
    }

    template<typename A0,
             typename A1,
             typename A2,
             typename A3>
    D_CONSTEXPR_CPP14
    vector(
        A0 _x,
        A1 _y,
        A2 _z,
        A3 _w,
        typename re_std::enable_if<
            ( (N == 4)                                     &&
              internal::linalg_component<A0, Type>::value  &&
              internal::linalg_component<A1, Type>::value  &&
              internal::linalg_component<A2, Type>::value  &&
              internal::linalg_component<A3, Type>::value ),
        int>::type = 0
    ) D_NOEXCEPT
        : m_data()
    {
        m_data[0] = static_cast<Type>(_x);
        m_data[1] = static_cast<Type>(_y);
        m_data[2] = static_cast<Type>(_z);
        m_data[3] = static_cast<Type>(_w);
    }

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    // from exactly N components, N above four, each an arithmetic type or
    // Type itself (C++11).
    template<typename... Args,
             typename re_std::enable_if<
                 ( (sizeof...(Args) == N)  &&
                   (N > 4)                 &&
                   internal::all_components<Type, Args...>::value ),
                 int>::type = 0>
    D_CONSTEXPR_CPP14
    vector(
        Args... _args
    ) D_NOEXCEPT
        : m_data()
    {
        const Type values[] = { static_cast<Type>(_args)... };

        for (size_type i = 0; i < N; ++i)
        {
            m_data[i] = values[i];
        }
    }
#endif

    // ---- named factories --------------------------------------------------

    // zeros: the zero vector.
    static D_CONSTEXPR vector
    zeros() D_NOEXCEPT
    {
        return vector();
    }

    // filled: every component equal to _value.
    static D_CONSTEXPR_CPP14 vector
    filled(Type _value) D_NOEXCEPT
    {
        vector v;

        kernel::fill(v.m_data, N, _value);

        return v;
    }

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    // from_array: build from a std::array of components (C++11).
    static D_CONSTEXPR_CPP14 vector
    from_array(const array_type& _components) D_NOEXCEPT
    {
        return vector(_components);
    }

    // as a std::array (C++11), implicitly: where code reads a geometry
    // result back into the std::array that was the point type before C++98
    // was the geometry's floor. (A constant expression from C++17, where
    // std::array's assignment through operator[] is one.)
    D_CONSTEXPR_CPP17
    operator array_type() const D_NOEXCEPT
    {
        array_type result = {};

        for (size_type i = 0; i < N; ++i)
        {
            result[i] = m_data[i];
        }

        return result;
    }
#endif

    // basis: the I-th standard basis vector (1 at I, 0 elsewhere).
    template<std::size_t I>
    static D_CONSTEXPR_CPP14 vector
    basis() D_NOEXCEPT
    {
        D_STATIC_ASSERT((I < N),
                        "vector::basis: the index must be below the "
                        "dimension.");

        vector v;

        v.m_data[I] = number_traits<Type>::one();

        return v;
    }

    // ---- size / access ----------------------------------------------------

    static D_CONSTEXPR size_type
    size() D_NOEXCEPT
    {
        return N;
    }

    D_CONSTEXPR const Type&
    operator[](size_type _i) const D_NOEXCEPT
    {
        return m_data[_i];
    }

    D_CONSTEXPR_CPP14 Type&
    operator[](size_type _i) D_NOEXCEPT
    {
        return m_data[_i];
    }

    D_CONSTEXPR const Type*
    data() const D_NOEXCEPT
    {
        return m_data;
    }

    // ---- iteration: the components, in order --------------------------------

    D_CONSTEXPR_CPP14 iterator
    begin() D_NOEXCEPT
    {
        return m_data;
    }

    D_CONSTEXPR_CPP14 iterator
    end() D_NOEXCEPT
    {
        return m_data + N;
    }

    D_CONSTEXPR const_iterator
    begin() const D_NOEXCEPT
    {
        return m_data;
    }

    D_CONSTEXPR const_iterator
    end() const D_NOEXCEPT
    {
        return m_data + N;
    }

    // named component accessors (only valid for sufficiently wide vectors).
    D_CONSTEXPR_CPP14 Type
    x() const D_NOEXCEPT
    {
        D_STATIC_ASSERT((N >= 1), "vector::x: requires dimension >= 1.");

        return m_data[0];
    }

    D_CONSTEXPR_CPP14 Type
    y() const D_NOEXCEPT
    {
        D_STATIC_ASSERT((N >= 2), "vector::y: requires dimension >= 2.");

        return m_data[1];
    }

    D_CONSTEXPR_CPP14 Type
    z() const D_NOEXCEPT
    {
        D_STATIC_ASSERT((N >= 3), "vector::z: requires dimension >= 3.");

        return m_data[2];
    }

    D_CONSTEXPR_CPP14 Type
    w() const D_NOEXCEPT
    {
        D_STATIC_ASSERT((N >= 4), "vector::w: requires dimension >= 4.");

        return m_data[3];
    }

    // with: a copy with component _i replaced by _value (immutable set).
    D_CONSTEXPR_CPP14 vector
    with(
        size_type _i,
        Type      _value
    ) const D_NOEXCEPT
    {
        vector v = *this;

        v.m_data[_i] = _value;

        return v;
    }

    // ---- element-wise arithmetic (fluent) ---------------------------------

    D_CONSTEXPR_CPP14 vector
    plus(const vector& _o) const D_NOEXCEPT
    {
        vector v;

        kernel::add(v.m_data, m_data, _o.m_data, N);

        return v;
    }

    D_CONSTEXPR_CPP14 vector
    minus(const vector& _o) const D_NOEXCEPT
    {
        vector v;

        kernel::sub(v.m_data, m_data, _o.m_data, N);

        return v;
    }

    D_CONSTEXPR_CPP14 vector
    scaled(Type _s) const D_NOEXCEPT
    {
        vector v;

        kernel::scale(v.m_data, m_data, _s, N);

        return v;
    }

    D_CONSTEXPR_CPP14 vector
    divided(Type _s) const D_NOEXCEPT
    {
        vector v;

        kernel::divide(v.m_data, m_data, _s, N);

        return v;
    }

    D_CONSTEXPR_CPP14 vector
    negated() const D_NOEXCEPT
    {
        vector v;

        kernel::negate(v.m_data, m_data, N);

        return v;
    }

    // hadamard: component-wise (Schur) product.
    D_CONSTEXPR_CPP14 vector
    hadamard(const vector& _o) const D_NOEXCEPT
    {
        vector v;

        kernel::hadamard(v.m_data, m_data, _o.m_data, N);

        return v;
    }

    // ---- products, norms, geometry ----------------------------------------

    // dot: for float, double and long double compensated, rounded once
    // from Dot2's pair (S404); dot_fast as written, each product rounded
    D_CONSTEXPR_CPP14 Type
    dot(const vector& _o) const D_NOEXCEPT
    {
        return kernel::dot(m_data, _o.m_data, N);
    }

    D_CONSTEXPR_CPP14 Type
    dot_fast(const vector& _o) const D_NOEXCEPT
    {
        return kernel::dot_fast(m_data, _o.m_data, N);
    }

    // cross: 3-vector cross product (compile error if N != 3).
    D_CONSTEXPR_CPP14 vector
    cross(const vector& _o) const D_NOEXCEPT
    {
        D_STATIC_ASSERT((N == 3), "vector::cross: only defined for 3-vectors.");

        vector v;

        kernel::cross(v.m_data, m_data, _o.m_data);

        return v;
    }

    // cross_fast: each part's two products rounded, then subtracted.
    D_CONSTEXPR_CPP14 vector
    cross_fast(const vector& _o) const D_NOEXCEPT
    {
        D_STATIC_ASSERT((N == 3),
                        "vector::cross_fast: only defined for 3-vectors.");

        vector v;

        kernel::cross_fast(v.m_data, m_data, _o.m_data);

        return v;
    }

    D_CONSTEXPR_CPP14 Type
    norm_squared() const D_NOEXCEPT
    {
        return kernel::norm_squared(m_data, N);
    }

    D_CONSTEXPR_CPP14 Type
    norm() const D_NOEXCEPT
    {
        return kernel::norm(m_data, N);
    }

    D_CONSTEXPR_CPP14 Type
    length() const D_NOEXCEPT
    {
        return norm();
    }

    // normalized: this vector over its norm; the zero vector stays zero;
    // for the C core's types, scaled first where a sum of squares would
    // leave the range (S256).
    D_CONSTEXPR_CPP14 vector
    normalized() const D_NOEXCEPT
    {
        vector v;

        kernel::normalize(v.m_data, m_data, N);

        return v;
    }

    // is_unit: whether the norm is within _tol of 1; given none, within
    // four of its epsilons of 1 (S157).
    D_CONSTEXPR_CPP14 bool
    is_unit() const D_NOEXCEPT
    {
        const Type n = norm();

        return is_unit(internal::linalg_tolerance(&n, &n, 1, true));
    }

    D_CONSTEXPR_CPP14 bool
    is_unit(magnitude_type _tol) const D_NOEXCEPT
    {
        return ( number_traits<Type>::magnitude(norm() -
                                                number_traits<Type>::one()) <=
                 _tol );
    }

    D_CONSTEXPR_CPP14 Type
    distance_squared(const vector& _o) const D_NOEXCEPT
    {
        return kernel::distance_squared(m_data, _o.m_data, N);
    }

    D_CONSTEXPR_CPP14 Type
    distance(const vector& _o) const D_NOEXCEPT
    {
        return kernel::distance(m_data, _o.m_data, N);
    }

    // projected_onto: the component along _o; onto the zero vector, zero.
    D_CONSTEXPR_CPP14 vector
    projected_onto(const vector& _o) const D_NOEXCEPT
    {
        vector v;

        kernel::project(v.m_data, m_data, _o.m_data, N);

        return v;
    }

    // rejected_from: what is left once the component along _o is removed.
    D_CONSTEXPR_CPP14 vector
    rejected_from(const vector& _o) const D_NOEXCEPT
    {
        vector v;

        kernel::reject(v.m_data, m_data, _o.m_data, N);

        return v;
    }

    // cos_angle: the cosine of the angle to _o; 0 when either is zero; for
    // the C core's types, scaled where the norms' product would leave the
    // range (S256).
    D_CONSTEXPR_CPP14 Type
    cos_angle(const vector& _o) const D_NOEXCEPT
    {
        return kernel::cos_angle(m_data, _o.m_data, N);
    }

    // angle_to: the angle to _o, in radians, its cosine clamped into [-1,
    // 1] so rounding past 1 gives 0. The C library's arc-cosine at run time,
    // a constant expression from C++20; for a type the C core does not
    // hold, through double, by its number_traits.
    D_CONSTEXPR_CPP20 Type
    angle_to(const vector& _o) const D_NOEXCEPT
    {
        const Type c   = cos_angle(_o);
        const Type one = number_traits<Type>::one();

        return kernel::from_root(
            internal::linalg_elementary<typename kernel::root_type>::acos(
                kernel::to_root( (c > one)  ? one  :
                                 (c < -one) ? -one :
                                              c )));
    }

    // lerp: (1 - t) this + t _o, each product rounded apart.
    D_CONSTEXPR_CPP14 vector
    lerp(
        const vector& _o,
        Type          _t
    ) const D_NOEXCEPT
    {
        vector v;

        kernel::lerp(v.m_data, m_data, _o.m_data, _t, N);

        return v;
    }

    // ---- functional bridge -----------------------------------------------

    // map: a new vector with _fn applied to each component.
    template<typename Fn>
    D_CONSTEXPR_CPP14 vector
    map(Fn _fn) const
    {
        vector v;

        for (size_type i = 0; i < N; ++i)
        {
            v.m_data[i] = static_cast<Type>(_fn(m_data[i]));
        }

        return v;
    }

    // reduce: a left fold of the components from _init.
    template<typename Acc,
             typename Fn>
    D_CONSTEXPR_CPP14 Acc
    reduce(
        Acc _init,
        Fn  _fn
    ) const
    {
        Acc acc = _init;

        for (size_type i = 0; i < N; ++i)
        {
            acc = _fn(acc, m_data[i]);
        }

        return acc;
    }

    // ---- reductions --------------------------------------------------------

    // sum: for float, double and long double compensated, rounded once
    // from Sum2's pair (S404); sum_fast as written, in order
    D_CONSTEXPR_CPP14 Type
    sum() const D_NOEXCEPT
    {
        return kernel::sum(m_data, N);
    }

    D_CONSTEXPR_CPP14 Type
    sum_fast() const D_NOEXCEPT
    {
        return kernel::sum_fast(m_data, N);
    }

    D_CONSTEXPR_CPP14 Type
    product() const D_NOEXCEPT
    {
        return kernel::product(m_data, N);
    }

    D_CONSTEXPR_CPP14 Type
    min_coeff() const D_NOEXCEPT
    {
        return (kernel::min)(m_data, N);
    }

    D_CONSTEXPR_CPP14 Type
    max_coeff() const D_NOEXCEPT
    {
        return (kernel::max)(m_data, N);
    }

    // equals: every component within _tol of _o's; given none, within four
    // of the largest epsilon the components carry times their largest
    // magnitude, exactly where they are exact (S157, S158).
    D_CONSTEXPR_CPP14 bool
    equals(const vector& _o) const D_NOEXCEPT
    {
        return kernel::equals(m_data,
                              _o.m_data,
                              internal::linalg_tolerance(m_data,
                                                         _o.m_data,
                                                         N,
                                                         false),
                              N);
    }

    D_CONSTEXPR_CPP14 bool
    equals(
        const vector&  _o,
        magnitude_type _tol
    ) const D_NOEXCEPT
    {
        return kernel::equals(m_data, _o.m_data, _tol, N);
    }

    // equal_to: every component == _o's (operator== spells it).
    D_CONSTEXPR_CPP14 bool
    equal_to(const vector& _o) const D_NOEXCEPT
    {
        return kernel::equal(m_data, _o.m_data, N);
    }

private:
    Type m_data[N];
};


//==============================================================================
// 2.  FREE FUNCTIONS
//==============================================================================

// 2.1    Operators
//------------------------------------------------------------------------------
// A scalar factor is any arithmetic type, converted to Type; the constraint
// is on the return type, which C++98 can spell.

template<typename    Type,
         std::size_t N>
D_CONSTEXPR_CPP14 vector<Type, N>
operator+(
    const vector<Type, N>& _a,
    const vector<Type, N>& _b
) D_NOEXCEPT
{
    return _a.plus(_b);
}

template<typename    Type,
         std::size_t N>
D_CONSTEXPR_CPP14 vector<Type, N>
operator-(
    const vector<Type, N>& _a,
    const vector<Type, N>& _b
) D_NOEXCEPT
{
    return _a.minus(_b);
}

template<typename    Type,
         std::size_t N>
D_CONSTEXPR_CPP14 vector<Type, N>
operator-(
    const vector<Type, N>& _a
) D_NOEXCEPT
{
    return _a.negated();
}

template<typename    Type,
         std::size_t N,
         typename    Scalar>
D_CONSTEXPR_CPP14
typename re_std::enable_if<re_std::is_arithmetic<Scalar>::value,
                           vector<Type, N> >::type
operator*(
    const vector<Type, N>& _v,
    Scalar                 _s
) D_NOEXCEPT
{
    return _v.scaled(static_cast<Type>(_s));
}

template<typename    Scalar,
         typename    Type,
         std::size_t N>
D_CONSTEXPR_CPP14
typename re_std::enable_if<re_std::is_arithmetic<Scalar>::value,
                           vector<Type, N> >::type
operator*(
    Scalar                 _s,
    const vector<Type, N>& _v
) D_NOEXCEPT
{
    return _v.scaled(static_cast<Type>(_s));
}

template<typename    Type,
         std::size_t N,
         typename    Scalar>
D_CONSTEXPR_CPP14
typename re_std::enable_if<re_std::is_arithmetic<Scalar>::value,
                           vector<Type, N> >::type
operator/(
    const vector<Type, N>& _v,
    Scalar                 _s
) D_NOEXCEPT
{
    return _v.divided(static_cast<Type>(_s));
}

template<typename    Type,
         std::size_t N>
D_CONSTEXPR_CPP14 bool
operator==(
    const vector<Type, N>& _a,
    const vector<Type, N>& _b
) D_NOEXCEPT
{
    return _a.equal_to(_b);
}

template<typename    Type,
         std::size_t N>
D_CONSTEXPR_CPP14 bool
operator!=(
    const vector<Type, N>& _a,
    const vector<Type, N>& _b
) D_NOEXCEPT
{
    return !(_a == _b);
}

// 2.2    Procedural spellings
//------------------------------------------------------------------------------
// Each delegates to its member; see the member for the meaning.

template<typename Type, std::size_t N>
D_CONSTEXPR_CPP14 Type
dot(const vector<Type, N>& _a, const vector<Type, N>& _b) D_NOEXCEPT
{
    return _a.dot(_b);
}

template<typename Type, std::size_t N>
D_CONSTEXPR_CPP14 Type
dot_fast(const vector<Type, N>& _a, const vector<Type, N>& _b) D_NOEXCEPT
{
    return _a.dot_fast(_b);
}

template<typename Type>
D_CONSTEXPR_CPP14 vector<Type, 3>
cross(const vector<Type, 3>& _a, const vector<Type, 3>& _b) D_NOEXCEPT
{
    return _a.cross(_b);
}

template<typename Type>
D_CONSTEXPR_CPP14 vector<Type, 3>
cross_fast(const vector<Type, 3>& _a, const vector<Type, 3>& _b) D_NOEXCEPT
{
    return _a.cross_fast(_b);
}

template<typename Type, std::size_t N>
D_CONSTEXPR_CPP14 Type
norm(const vector<Type, N>& _v) D_NOEXCEPT
{
    return _v.norm();
}

template<typename Type, std::size_t N>
D_CONSTEXPR_CPP14 Type
length(const vector<Type, N>& _v) D_NOEXCEPT
{
    return _v.norm();
}

template<typename Type, std::size_t N>
D_CONSTEXPR_CPP14 Type
norm_squared(const vector<Type, N>& _v) D_NOEXCEPT
{
    return _v.norm_squared();
}

template<typename Type, std::size_t N>
D_CONSTEXPR_CPP14 vector<Type, N>
normalize(const vector<Type, N>& _v) D_NOEXCEPT
{
    return _v.normalized();
}

template<typename Type, std::size_t N>
D_CONSTEXPR_CPP14 vector<Type, N>
scale(const vector<Type, N>& _v, Type _s) D_NOEXCEPT
{
    return _v.scaled(_s);
}

template<typename Type, std::size_t N>
D_CONSTEXPR_CPP14 Type
distance(const vector<Type, N>& _a, const vector<Type, N>& _b) D_NOEXCEPT
{
    return _a.distance(_b);
}

template<typename Type, std::size_t N>
D_CONSTEXPR_CPP20 Type
angle(const vector<Type, N>& _a, const vector<Type, N>& _b) D_NOEXCEPT
{
    return _a.angle_to(_b);
}

template<typename Type, std::size_t N>
D_CONSTEXPR_CPP14 Type
cos_angle(const vector<Type, N>& _a, const vector<Type, N>& _b) D_NOEXCEPT
{
    return _a.cos_angle(_b);
}

template<typename Type, std::size_t N>
D_CONSTEXPR_CPP14 vector<Type, N>
project(const vector<Type, N>& _v, const vector<Type, N>& _onto) D_NOEXCEPT
{
    return _v.projected_onto(_onto);
}

template<typename Type, std::size_t N>
D_CONSTEXPR_CPP14 vector<Type, N>
reject(const vector<Type, N>& _v, const vector<Type, N>& _from) D_NOEXCEPT
{
    return _v.rejected_from(_from);
}

template<typename Type, std::size_t N>
D_CONSTEXPR_CPP14 vector<Type, N>
hadamard(const vector<Type, N>& _a, const vector<Type, N>& _b) D_NOEXCEPT
{
    return _a.hadamard(_b);
}

template<typename Type, std::size_t N>
D_CONSTEXPR_CPP14 vector<Type, N>
lerp(
    const vector<Type, N>& _a,
    const vector<Type, N>& _b,
    Type                   _t
) D_NOEXCEPT
{
    return _a.lerp(_b, _t);
}

template<typename Type, std::size_t N>
D_CONSTEXPR_CPP14 Type
sum(const vector<Type, N>& _v) D_NOEXCEPT
{
    return _v.sum();
}

template<typename Type, std::size_t N>
D_CONSTEXPR_CPP14 Type
sum_fast(const vector<Type, N>& _v) D_NOEXCEPT
{
    return _v.sum_fast();
}

template<typename Type, std::size_t N>
D_CONSTEXPR_CPP14 bool
approx_equal(
    const vector<Type, N>& _a,
    const vector<Type, N>& _b
) D_NOEXCEPT
{
    return _a.equals(_b);
}

template<typename Type, std::size_t N>
D_CONSTEXPR_CPP14 bool
approx_equal(
    const vector<Type, N>&                       _a,
    const vector<Type, N>&                       _b,
    typename number_traits<Type>::magnitude_type _tol
) D_NOEXCEPT
{
    return _a.equals(_b, _tol);
}

// 2.3    Vectors of complex numbers
//------------------------------------------------------------------------------
// A vector of math::complex<T>'s inner product and norms (S322, S354). dot
// stays the bilinear sum of a_i b_i, the matrix product's row by column;
// vdot(a, b) is the sum of conj(a_i) b_i, from 0 in order, as Julia's dot,
// NumPy's vdot and BLAS's zdotc conjugate a, the language's dot's bits for
// a dense vector (expr/matrix_function.hpp), and of a real vector its dot;
// norm, length and norm_squared are of the moduli, a T: the C core's scaled
// norm, and sum of squares, of the 2N parts, re and im in turn, so that a norm
// the type holds is never an infinity or 0 for a square that overflowed or
// underflowed; normalize divides each component by the norm, as a real
// number (G.5); distance is the norm of the difference. Angles stay
// refused at compile time, as no order of the complex numbers is a field's.

template<typename Type, std::size_t N>
D_CONSTEXPR_CPP14 Type
vdot(const vector<Type, N>& _a, const vector<Type, N>& _b) D_NOEXCEPT
{
    return _a.dot(_b);
}

template<typename Type, std::size_t N>
D_CONSTEXPR_CPP14 complex<Type>
vdot(
    const vector<complex<Type>, N>& _a,
    const vector<complex<Type>, N>& _b
) D_NOEXCEPT
{
    complex<Type> sum;

    // in order, from 0
    for (std::size_t i = 0; i < N; ++i)
    {
        sum += (conj(_a[i]) * _b[i]);
    }

    return sum;
}

NS_INTERNAL

    // linalg_parts_of
    //   function: a complex vector's 2N parts, re and im in turn, into
    // _parts.
    template<typename Type, std::size_t N>
    D_CONSTEXPR_CPP14 void
    linalg_parts_of(
        const vector<complex<Type>, N>& _v,
        Type*                           _parts
    ) D_NOEXCEPT
    {
        // each component's two parts, in turn
        for (std::size_t i = 0; i < N; ++i)
        {
            _parts[2 * i]       = _v[i].real();
            _parts[(2 * i) + 1] = _v[i].imag();
        }

        return;
    }

NS_END  // internal

template<typename Type, std::size_t N>
D_CONSTEXPR_CPP14 Type
norm(const vector<complex<Type>, N>& _v) D_NOEXCEPT
{
    Type parts[2 * N] = {};

    internal::linalg_parts_of(_v, parts);

    return internal::linalg_kernel<Type>::norm(parts, 2 * N);
}

template<typename Type, std::size_t N>
D_CONSTEXPR_CPP14 Type
length(const vector<complex<Type>, N>& _v) D_NOEXCEPT
{
    return norm(_v);
}

template<typename Type, std::size_t N>
D_CONSTEXPR_CPP14 Type
norm_squared(const vector<complex<Type>, N>& _v) D_NOEXCEPT
{
    Type parts[2 * N] = {};

    internal::linalg_parts_of(_v, parts);

    return internal::linalg_kernel<Type>::norm_squared(parts, 2 * N);
}

template<typename Type, std::size_t N>
D_CONSTEXPR_CPP14 vector<complex<Type>, N>
normalize(const vector<complex<Type>, N>& _v) D_NOEXCEPT
{
    const Type               n = norm(_v);
    vector<complex<Type>, N> out;

    // each component over the norm, a real divisor
    for (std::size_t i = 0; i < N; ++i)
    {
        out[i] = (_v[i] / n);
    }

    return out;
}

template<typename Type, std::size_t N>
D_CONSTEXPR_CPP14 Type
distance(
    const vector<complex<Type>, N>& _a,
    const vector<complex<Type>, N>& _b
) D_NOEXCEPT
{
    return norm(vector<complex<Type>, N>(_a - _b));
}


//==============================================================================
// 3.  CONVENIENCE ALIASES
//==============================================================================
// The alias templates are C++11's; the double ones are types at every level.

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
template<typename Type = double> using vector2 = vector<Type, 2>;
template<typename Type = double> using vector3 = vector<Type, 3>;
template<typename Type = double> using vector4 = vector<Type, 4>;
#endif

typedef vector<double, 2> vec2d;
typedef vector<double, 3> vec3d;
typedef vector<double, 4> vec4d;

}  // linalg
NS_END  // math
NS_END  // djinterp


#endif  // DJINTERP_MATH_LINEAR_ALGEBRA_VECTOR_HPP
