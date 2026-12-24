/*******************************************************************************
* djinterp [math]                                              linalg_common.hpp
*
* Foundation of the linear-algebra subframework.
*   Single place for the things every linalg header needs: the nested
* djinterp::math::linalg namespace, forward declarations of vector / matrix,
* the road from an element type to the kernels that compute with it, the
* structural trait families (is_vector / is_matrix / is_square_matrix with
* their _v and concept parallels), and the default comparison tolerance.
*
*   A FACE OVER THE C CORE. The kernels are c/math/vector.h's, matrix.h's and
* quaternion.h's, for float, double and long double;
* internal::linalg_kernel<Type> forwards to them through the overloads that name
* each kernel once for the three, and for any other element type - an integer, a
* user's numeric type
* - runs the same operations in the type's own arithmetic, taking a root
* through double as the subframework always has: the generic path, kept by
* the owner's ruling. A root has two bodies, the C library's and a pure-
* arithmetic one, correctly rounded both, so the same bit for bit: below
* C++14 a face takes the C core's one name, whichever body the program's
* D_CFG_MATH_LIBRARY gives it, from C++14 the pure one, and from C++20
* whichever std::is_constant_evaluated asks for. An angle's arc-cosine has no
* correctly rounded constant form, so an angle is the one name's at run time
* at every level, and a constant expression from C++20.
*   math::complex<T> takes the generic path, its arithmetic the C core's
* complex_number.h's, and its determinant LU's with partial pivoting by
* magnitude, as complex_matrix.h's, rather than Bareiss's, which every other
* type there keeps: its determinant and inverse are complex_matrix.h's bit for
* bit (S315). Its sums - dot, sum, the products, the trace and the power - are
* compensated as the C families' are, each part rounded once from Dot2's or
* Sum2's pair by vector.h's accumulator (linalg_sums), and its solve refined
* with extra precision: both complex_matrix.h's bit for bit, their _fast forms
* the formulas as written, solve_fast complex_matrix.h's elimination (S411).
* Every other type's sums are the formulas, exact for an exact type, and its
* solve its elimination.
*   The generic path's norms and distances sum number_modulus_squared, x * x
* for a number of a real value and, for a value's complex number, its
* modulus squared, so a vector of values holding complex numbers has the
* norm of its moduli, the language's (S355).
*   The quaternion kernels are c/math/quaternion.h's, accurate by default: the
* product, inverse, quotients, rotation and matrices sums of exact products,
* each part rounded once, and the former formulas the _fast forms (S358 to
* S365). The generic path takes the algebra in the type's arithmetic by the
* same definitions, and slerp, exp, log, sqrt and pow through double, by the
* C core's double pure bodies.
*
* NAMESPACE NOTE:
*   Unlike the geometry subframework, which is flat in djinterp::math, the
* linear-algebra types live one level deeper in djinterp::math::linalg. This is
* deliberate: `vector`, `matrix`, `transpose`, and especially `dot` (already
* defined in expression.hpp) would otherwise collide in the shared math
* namespace. Pull them in with `using namespace djinterp::math::linalg;` or
* qualify as `linalg::vector<...>`.
*
* DUAL-API NOTE:
*   Every operation is exposed twice: as a const member returning a new value
* (so it chains, `a.transposed().times(a).trace()`) and as a free function in
* the linalg namespace (so it reads procedurally, `trace(times(transpose(a),
* a))`). The free functions are thin and delegate to the members; the two
* spellings always compute the same thing.
*
* HOW TO USE
* ----------
*   Included by every linear-algebra header. It gives the namespace, the
* forward declarations, the road from an element type to the C core's kernels
* or the generic path, the structural traits and default_tolerance.
*
* OPTIONS
* -------
*   default_tolerance<T>() is what every comparison and factorization takes
* when the caller gives none.
*
* CONFIGURATION
* -------------
*   D_CFG_MATH_MATRIX_REFINE_STEPS (cfg_mat.h) bounds the generic path's refined
* solve, as it bounds matrix.h's. It compiles at every level from C++98; its _v
* forms are from C++14 and its concepts from C++20.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/modules/math/cpp/linear_algebra/linalg_common.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.22
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  FORWARD DECLARATIONS
    --------------------
2.  KERNELS
    -------
    1.  Families
    2.  Elementary functions, chosen by level
    3.  The C families
    4.  The generic path
    5.  Scalar helpers, and the headers not yet on the C core
3.  DEFAULT TOLERANCE
    -----------------
4.  STRUCTURAL TRAITS
    -----------------
*/

#ifndef DJINTERP_MATH_LINEAR_ALGEBRA_LINALG_COMMON_HPP
#define DJINTERP_MATH_LINEAR_ALGEBRA_LINALG_COMMON_HPP 1

// std
#include <cfloat>                        // DBL_EPSILON
#include <cstddef>                       // std::size_t
#include <limits>                        // std::numeric_limits
// djinterp
#include "../../../../cpp/djinterp.hpp"            // framework root
#include "../../c/linear_algebra/matrix/matrix.h"  // the C core: d_matrix_*
// the C core: d_quaternion_*
#include "../../c/quaternion/quaternion.h"
// the C core: d_vector_*, d_math_*
#include "../../c/linear_algebra/vector/vector.h"
#include "../number_traits.hpp"               // number_traits
// re_std
#include "../../../../../re_std/cpp/type_traits/decay.hpp"              // decay
// integral_constant
#include "../../../../../re_std/cpp/type_traits/integral_constant.hpp"
// is_arithmetic
#include "../../../../../re_std/cpp/type_traits/is_arithmetic.hpp"
// is_same
#include "../../../../../re_std/cpp/type_traits/is_same.hpp"
// std, from C++20 (the level is known only once the root is in)
#if D_ENV_LANG_IS_CPP20_OR_HIGHER
    #include <type_traits>               // std::is_constant_evaluated
#endif


NS_DJINTERP
NS_MATH


//==============================================================================
// 1.  FORWARD DECLARATIONS
//==============================================================================

// complex
//   class: a complex number of float, double or long double parts, the C
// core's (defined in ../complex.hpp), in djinterp::math.
template<typename Type>
class complex;

namespace linalg
{

// vector
//   class: fixed-size column vector (defined in vector.hpp).
template<typename    Type,
         std::size_t N>
class vector;

// matrix
//   class: fixed-size, row-major matrix (defined in matrix.hpp).
template<typename    Type,
         std::size_t Rows,
         std::size_t Cols>
class matrix;


//==============================================================================
// 2.  KERNELS
//==============================================================================

// 2.1    Families
//------------------------------------------------------------------------------
NS_INTERNAL

    // linalg_family_of
    //   trait: 1 when the C core holds Type (float, double, long double),
    // 0 for the generic path.
    template<typename Type>
    struct linalg_family_of
    {
        enum
        {
            value = ( (re_std::is_same<Type, float>::value)   ||
                      (re_std::is_same<Type, double>::value)  ||
                      (re_std::is_same<Type, long double>::value) ) ? 1 : 0
        };
    };

    // linalg_kernel
    //   trait: the operations on Type's vectors, chosen by its family.
    template<typename Type,
             int      Family = linalg_family_of<Type>::value>
    struct linalg_kernel;

    // linalg_by_lu
    //   trait: 1 where the generic path's determinant is LU's, partial
    // pivoting by magnitude, as the C core's are: math::complex<T>, whose
    // determinant is then complex_matrix.h's, bit for bit; 0 for every other
    // type it takes, whose determinant stays Bareiss's fraction-free
    // elimination, exact where the type is.
    template<typename Type>
    struct linalg_by_lu
    {
        enum
        {
            value = 0
        };
    };

    template<typename Type>
    struct linalg_by_lu<complex<Type> >
    {
        enum
        {
            value = 1
        };
    };

    // linalg_method
    //   type: a tag naming one of two methods, chosen by a trait's value.
    template<int Method>
    struct linalg_method
    {};

    // linalg_c_acc
    //   trait: the C core's accumulator for the family of type Type, which
    // vector.h's d_internal_vector_acc_* overloads take: the generic path's
    // complex sums add each part to one as the C core's do (S411).
    template<typename Type>
    struct linalg_c_acc;

    template<>
    struct linalg_c_acc<float>
    {
        typedef struct dj_internal_vector_acc_f type;
    };

    template<>
    struct linalg_c_acc<double>
    {
        typedef struct dj_internal_vector_acc_dbl type;
    };

    template<>
    struct linalg_c_acc<long double>
    {
        typedef struct dj_internal_vector_acc_ldbl type;
    };

    // linalg_sums
    //   trait: the generic path's sums of products and of terms, strided:
    // for every type but math::complex<T>, the formula as written, each
    // product rounded and added in order from zero - the generic path's
    // one formula, exact for an exact type.
    template<typename Type>
    struct linalg_sums
    {
        typedef number_traits<Type> traits;

        static D_CONSTEXPR_CPP14 Type
        dot(const Type* _a,
            std::size_t _sa,
            const Type* _b,
            std::size_t _sb,
            std::size_t _n)
        {
            Type acc = traits::zero();

            for (std::size_t k = 0; k < _n; ++k)
            {
                acc += _a[k * _sa] * _b[k * _sb];
            }

            return acc;
        }

        static D_CONSTEXPR_CPP14 Type
        sum(const Type* _a, std::size_t _sa, std::size_t _n)
        {
            Type acc = traits::zero();

            for (std::size_t k = 0; k < _n; ++k)
            {
                acc += _a[k * _sa];
            }

            return acc;
        }
    };

    // linalg_sums (math::complex)
    //   trait: each part of a sum of complex products or terms rounded once
    // from Dot2's or Sum2's pair by the C core's accumulator, as
    // complex_matrix.h's d_complex_matrix_multiply rounds a product's entry,
    // bit for bit (S410, S411); operands out of range scaled as it scales them,
    // every product 0 the constant's parts plus 0, and a NaN or an infinity the
    // formula as written. Either factor of a product may be real, T, taken as
    // itself, as C99's G.5 takes it (the language's mixed products, S349,
    // S412): its part's products are the real factor's with the other's part
    // alone.
    template<typename T>
    struct linalg_sums<complex<T> >
    {
        typedef complex<T>                       Type;
        typedef T                                part_type;
        typedef typename linalg_c_acc<T>::type   acc;

        // the formula as written: c + sign sum a (x + t), in order, each
        // product math::complex's, a real factor's complex_number.h's by a real
        template<typename A,
                 typename X>
        static D_CONSTEXPR_CPP14 Type
        naive(const Type& _c,
              bool        _minus,
              const A*    _a,
              std::size_t _sa,
              const X*    _x,
              std::size_t _sx,
              const X*    _t,
              bool        _tailed,
              std::size_t _n)
        {
            Type acc_z = _c;

            for (std::size_t k = 0; k < _n; ++k)
            {
                const Type p = _a[k * _sa] * _x[k * _sx];

                acc_z = _minus ? (acc_z - p) : (acc_z + p);

                // the tail's product after it
                if (_tailed)
                {
                    const Type q = _a[k * _sa] * _t[k];

                    acc_z = _minus ? (acc_z - q) : (acc_z + q);
                }
            }

            return acc_z;
        }

        // the larger of _reach and _z's parts' reach; *_largest the larger
        // of it and their magnitudes
        static D_CONSTEXPR_CPP14 int
        survey(const Type& _z, int _reach, T* _largest)
        {
            const T   parts[2] = { _z.real(), _z.imag() };
            int       reach    = _reach;

            for (int p = 0; p < 2; ++p)
            {
                const int r = d_internal_vector_reach_of(parts[p]);
                const T   a = (parts[p] < T(0)) ? -parts[p] : parts[p];

                reach = (r > reach) ? r : reach;

                // a NaN keeps no largest
                if (a > *_largest)
                {
                    *_largest = a;
                }
            }

            return reach;
        }

        // a real operand's reach and largest, as of _v + 0i
        static D_CONSTEXPR_CPP14 int
        survey(T _v, int _reach, T* _largest)
        {
            const int r = d_internal_vector_reach_of(_v);
            const T   a = (_v < T(0)) ? -_v : _v;

            // a NaN keeps no largest
            if (a > *_largest)
            {
                *_largest = a;
            }

            return (r > _reach) ? r : _reach;
        }

        // part _p of _a _x into *_acc, negated where _minus, scaled first
        static D_CONSTEXPR_CPP14 void
        part(acc* _acc, int _p, bool _minus, const Type& _a, const Type& _x,
             int _ka, int _kx)
        {
            const bool scaled = ( (_ka != 0) ||
                                  (_kx != 0) );
            const T    sign   = _minus ? T(-1) : T(1);
            T          ar     = _a.real();
            T          ai     = _a.imag();
            T          xr     = sign * _x.real();
            T          xi     = sign * _x.imag();

            // the factors scaled, where the operands leave the range
            if (scaled)
            {
                ar = d_internal_vector_scaled(ar, _ka);
                ai = d_internal_vector_scaled(ai, _ka);
                xr = d_internal_vector_scaled(xr, _kx);
                xi = d_internal_vector_scaled(xi, _kx);
            }

            // the real part: re re less im im; the imaginary: re im, im re
            if (_p == 0)
            {
                d_internal_vector_acc_add(_acc, ar, xr);
                d_internal_vector_acc_add(_acc, ai, -xi);
            }
            else
            {
                d_internal_vector_acc_add(_acc, ar, xi);
                d_internal_vector_acc_add(_acc, ai, xr);
            }
        }

        // part _p of a real _a times _x: _a times _x's part _p alone
        static D_CONSTEXPR_CPP14 void
        part(acc* _acc, int _p, bool _minus, T _a, const Type& _x, int _ka,
             int _kx)
        {
            T a = _a;
            T x = _minus ? -((_p == 0) ? _x.real() : _x.imag())
                         : ((_p == 0) ? _x.real() : _x.imag());

            // the factors scaled, where the operands leave the range
            if ( (_ka != 0) ||
                 (_kx != 0) )
            {
                a = d_internal_vector_scaled(a, _ka);
                x = d_internal_vector_scaled(x, _kx);
            }

            d_internal_vector_acc_add(_acc, a, x);
        }

        // part _p of _a times a real _x: _a's part _p alone times _x
        static D_CONSTEXPR_CPP14 void
        part(acc* _acc, int _p, bool _minus, const Type& _a, T _x, int _ka,
             int _kx)
        {
            T a = (_p == 0) ? _a.real() : _a.imag();
            T x = _minus ? -_x : _x;

            // the factors scaled, where the operands leave the range
            if ( (_ka != 0) ||
                 (_kx != 0) )
            {
                a = d_internal_vector_scaled(a, _ka);
                x = d_internal_vector_scaled(x, _kx);
            }

            d_internal_vector_acc_add(_acc, a, x);
        }

        // c + sign sum a (x + t), each part rounded once: complex_matrix.h's
        // d_internal_complex_matrix_dot2_dbl, step for step, where both factors
        // are complex; A and X each Type or T
        template<typename A,
                 typename X>
        static D_CONSTEXPR_CPP14 Type
        dot2(const Type& _c,
             bool        _minus,
             const A*    _a,
             std::size_t _sa,
             const X*    _x,
             std::size_t _sx,
             const X*    _t,
             bool        _tailed,
             std::size_t _n)
        {
            const T     c[2]   = { _c.real(), _c.imag() };
            T           out[2] = { c[0], c[1] };
            T           la     = T(0);
            T           lx     = T(0);
            T           lc     = T(0);
            int         reach  = 0;
            int         ka     = 0;
            int         kx     = 0;
            int         bits   = 0;
            std::size_t left   = 4 * _n;

            // each operand's reach and largest part
            for (std::size_t k = 0; k < _n; ++k)
            {
                reach = survey(_a[k * _sa], reach, &la);
                reach = survey(_x[k * _sx], reach, &lx);
                reach = _tailed ? survey(_t[k], reach, &lx) : reach;
            }

            reach = survey(_c, reach, &lc);

            // a NaN or an infinity: the formula as written
            if (reach == 2)
            {
                return naive(_c, _minus, _a, _sa, _x, _sx, _t, _tailed, _n);
            }

            // every product 0: _c's parts, +0 for either zero
            if ( (la == T(0)) ||
                 (lx == T(0)) )
            {
                return Type(c[0] + T(0), c[1] + T(0));
            }

            // out of range: each operand by its largest part's power
            if (reach == 1)
            {
                ka = d_internal_vector_exponent_of(la);
                kx = d_internal_vector_exponent_of(lx);
            }

            // the products' sum lies below 2^(ka + kx + 2 + bits)
            while (left > 0)
            {
                ++bits;
                left /= 2;
            }

            for (int p = 0; p < 2; ++p)
            {
                const int  top = ka + kx + bits +
                                 std::numeric_limits<T>::digits + 3;
                const bool above = ( (reach == 1)    &&
                                     (c[p] != T(0))  &&
                                     (d_internal_vector_exponent_of(c[p]) >
                                      top) );
                acc run = d_internal_vector_acc_of(
                    above ? T(0) : d_internal_vector_scaled(c[p], ka + kx));

                // each product of the part's two kinds, the tail's with them
                for (std::size_t k = 0; k < _n; ++k)
                {
                    part(&run, p, _minus, _a[k * _sa], _x[k * _sx], ka, kx);

                    if (_tailed)
                    {
                        part(&run, p, _minus, _a[k * _sa], _t[k], ka, kx);
                    }
                }

                // a part of _c far above every product: its own
                out[p] = above ? c[p]
                               : d_internal_vector_acc_round(run, ka + kx);
            }

            return Type(out[0], out[1]);
        }

        static D_CONSTEXPR_CPP14 Type
        dot(const Type* _a,
            std::size_t _sa,
            const Type* _b,
            std::size_t _sb,
            std::size_t _n)
        {
            return dot2(Type(), false, _a, _sa, _b, _sb, _b, false, _n);
        }

        // each part by Sum2, as vector.h sums the family's terms: scaled by
        // d_internal_vector_acc_scale's power where a partial sum could
        // overflow, +0 for an exact zero, and where a part is a NaN or an
        // infinity, the terms as written
        static D_CONSTEXPR_CPP14 Type
        sum(const Type* _a, std::size_t _sa, std::size_t _n)
        {
            T   out[2]  = { T(0), T(0) };
            T   largest = T(0);
            int reach   = 0;
            int k       = 0;

            for (std::size_t i = 0; i < _n; ++i)
            {
                reach = survey(_a[i * _sa], reach, &largest);
            }

            // a NaN or an infinity: the terms as written
            if (reach == 2)
            {
                return formula_sum(_a, _sa, _n);
            }

            k = d_internal_vector_acc_scale(largest, _n);

            for (int p = 0; p < 2; ++p)
            {
                acc s = d_internal_vector_acc_of(T(0));

                // each term into the running sum, scaled where k says
                for (std::size_t i = 0; i < _n; ++i)
                {
                    T v = (p == 0) ? _a[i * _sa].real()
                                   : _a[i * _sa].imag();

                    if (k != 0)
                    {
                        v = d_internal_vector_scaled(v, k);
                    }

                    d_internal_vector_acc_add_term(&s, v);
                }

                out[p] = d_internal_vector_acc_round(s, k);
            }

            return Type(out[0], out[1]);
        }

        // the terms as written, in order
        static D_CONSTEXPR_CPP14 Type
        formula_sum(const Type* _a, std::size_t _sa, std::size_t _n)
        {
            Type acc_z = Type();

            for (std::size_t i = 0; i < _n; ++i)
            {
                acc_z += _a[i * _sa];
            }

            return acc_z;
        }

        // whether each of the _n entries _a[i _sa] is finite
        static D_CONSTEXPR_CPP14 bool
        finite(const Type* _a, std::size_t _sa, std::size_t _n)
        {
            T   largest = T(0);
            int reach   = 0;

            for (std::size_t i = 0; i < _n; ++i)
            {
                reach = survey(_a[i * _sa], reach, &largest);
            }

            return (reach != 2);
        }

        // *_x + *_tail += _d, part by part, the pair renormalized
        static D_CONSTEXPR_CPP14 void
        add_pair(Type* _x, Type* _tail, const Type& _d)
        {
            T xr = _x->real();
            T xi = _x->imag();
            T tr = _tail->real();
            T ti = _tail->imag();

            d_internal_vector_add_pair(&xr, &tr, _d.real());
            d_internal_vector_add_pair(&xi, &ti, _d.imag());

            *_x    = Type(xr, xi);
            *_tail = Type(tr, ti);
        }
    };

NS_END  // internal

// 2.2    Elementary functions, chosen by level
//------------------------------------------------------------------------------
// The two roots are the same bit for bit; which runs is a matter of what the
// level can evaluate at compile time. The arc-cosine, sine and cosine have no
// correctly rounded constant form, so each is the C library's at run time at
// every level and a constant expression from C++20. Each is one whole
// function per level.
NS_INTERNAL

    template<typename Type>
    struct linalg_elementary
    {
#if D_MATH_CONSTANT_EVALUATION
        static constexpr Type
        sqrt(Type _x) noexcept
        {
            if (std::is_constant_evaluated())
            {
                return d_internal_math_sqrt_pure(_x);
            }

            return d_math_sqrt(_x);
        }
#elif D_MATH_CONSTANT_KERNELS
        static constexpr Type
        sqrt(Type _x) noexcept
        {
            return d_internal_math_sqrt_pure(_x);
        }
#else
        static Type
        sqrt(Type _x) D_NOEXCEPT
        {
            return d_math_sqrt(_x);
        }
#endif  // D_MATH_CONSTANT_EVALUATION

        // norm, distance, normalize, cos_angle
        //   the C core's, scaled where a sum of squares would leave the
        // range (S256), in the form the level allows, as sqrt.
#if D_MATH_CONSTANT_EVALUATION
        static constexpr Type
        norm(const Type* _a, std::size_t _n) noexcept
        {
            if (std::is_constant_evaluated())
            {
                return d_internal_vector_norm_pure(_a, _n);
            }

            return d_vector_norm(_a, _n);
        }

        static constexpr Type
        distance(const Type* _a, const Type* _b, std::size_t _n) noexcept
        {
            if (std::is_constant_evaluated())
            {
                return d_internal_vector_distance_pure(_a, _b, _n);
            }

            return d_vector_distance(_a, _b, _n);
        }

        static constexpr void
        normalize(Type* _out, const Type* _a, std::size_t _n) noexcept
        {
            if (std::is_constant_evaluated())
            {
                d_internal_vector_normalize_pure(_out, _a, _n);
            }
            else
            {
                d_vector_normalize(_out, _a, _n);
            }
        }

        static constexpr Type
        cos_angle(const Type* _a, const Type* _b, std::size_t _n) noexcept
        {
            if (std::is_constant_evaluated())
            {
                return d_internal_vector_cos_angle_pure(_a, _b, _n);
            }

            return d_vector_cos_angle(_a, _b, _n);
        }
#elif D_MATH_CONSTANT_KERNELS
        static constexpr Type
        norm(const Type* _a, std::size_t _n) noexcept
        {
            return d_internal_vector_norm_pure(_a, _n);
        }

        static constexpr Type
        distance(const Type* _a, const Type* _b, std::size_t _n) noexcept
        {
            return d_internal_vector_distance_pure(_a, _b, _n);
        }

        static constexpr void
        normalize(Type* _out, const Type* _a, std::size_t _n) noexcept
        {
            d_internal_vector_normalize_pure(_out, _a, _n);
        }

        static constexpr Type
        cos_angle(const Type* _a, const Type* _b, std::size_t _n) noexcept
        {
            return d_internal_vector_cos_angle_pure(_a, _b, _n);
        }
#else
        static Type
        norm(const Type* _a, std::size_t _n) D_NOEXCEPT
        {
            return d_vector_norm(_a, _n);
        }

        static Type
        distance(const Type* _a, const Type* _b, std::size_t _n) D_NOEXCEPT
        {
            return d_vector_distance(_a, _b, _n);
        }

        static void
        normalize(Type* _out, const Type* _a, std::size_t _n) D_NOEXCEPT
        {
            d_vector_normalize(_out, _a, _n);
        }

        static Type
        cos_angle(const Type* _a, const Type* _b, std::size_t _n) D_NOEXCEPT
        {
            return d_vector_cos_angle(_a, _b, _n);
        }
#endif  // D_MATH_CONSTANT_EVALUATION

        // acos, sin, cos
        //   the library's at run time; constant expressions from C++20.
#if D_MATH_CONSTANT_EVALUATION
        static constexpr Type
        acos(Type _x) noexcept
        {
            if (std::is_constant_evaluated())
            {
                return d_internal_math_acos_pure(_x);
            }

            return d_math_acos(_x);
        }

        static constexpr Type
        sin(Type _x) noexcept
        {
            if (std::is_constant_evaluated())
            {
                return d_internal_math_sin_pure(_x);
            }

            return d_math_sin(_x);
        }

        static constexpr Type
        cos(Type _x) noexcept
        {
            if (std::is_constant_evaluated())
            {
                return d_internal_math_cos_pure(_x);
            }

            return d_math_cos(_x);
        }
#else
        static Type
        acos(Type _x) D_NOEXCEPT
        {
            return d_math_acos(_x);
        }

        static Type
        sin(Type _x) D_NOEXCEPT
        {
            return d_math_sin(_x);
        }

        static Type
        cos(Type _x) D_NOEXCEPT
        {
            return d_math_cos(_x);
        }
#endif  // D_MATH_CONSTANT_EVALUATION
    };

NS_END  // internal

// 2.3    The C families
//------------------------------------------------------------------------------
// One line per operation, forwarding to c/math/vector.h; the roots through
// linalg_elementary, so the C core's pure body and one name are chosen by
// level.
NS_INTERNAL

    template<typename Type>
    struct linalg_kernel<Type, 1>
    {
        typedef Type               root_type;
        typedef linalg_elementary<Type> roots;

        // a scalar to the root type and back: the type itself.
        static D_CONSTEXPR Type
        to_root(Type _x) D_NOEXCEPT
        {
            return _x;
        }

        static D_CONSTEXPR Type
        from_root(Type _x) D_NOEXCEPT
        {
            return _x;
        }

        static D_CONSTEXPR_CPP14 void
        fill(Type* _out, std::size_t _n, Type _value) D_NOEXCEPT
        {
            d_vector_fill(_out, _n, _value);
        }

        static D_CONSTEXPR_CPP14 void
        add(Type* _out, const Type* _a, const Type* _b, std::size_t _n)
            D_NOEXCEPT
        {
            d_vector_add(_out, _a, _b, _n);
        }

        static D_CONSTEXPR_CPP14 void
        sub(Type* _out, const Type* _a, const Type* _b, std::size_t _n)
            D_NOEXCEPT
        {
            d_vector_sub(_out, _a, _b, _n);
        }

        static D_CONSTEXPR_CPP14 void
        scale(Type* _out, const Type* _a, Type _s, std::size_t _n) D_NOEXCEPT
        {
            d_vector_scale(_out, _a, _s, _n);
        }

        static D_CONSTEXPR_CPP14 void
        divide(Type* _out, const Type* _a, Type _s, std::size_t _n) D_NOEXCEPT
        {
            d_vector_divide(_out, _a, _s, _n);
        }

        static D_CONSTEXPR_CPP14 void
        negate(Type* _out, const Type* _a, std::size_t _n) D_NOEXCEPT
        {
            d_vector_negate(_out, _a, _n);
        }

        static D_CONSTEXPR_CPP14 void
        hadamard(Type* _out, const Type* _a, const Type* _b, std::size_t _n)
            D_NOEXCEPT
        {
            d_vector_hadamard(_out, _a, _b, _n);
        }

        static D_CONSTEXPR_CPP14 void
        lerp(Type*       _out,
             const Type* _a,
             const Type* _b,
             Type        _t,
             std::size_t _n) D_NOEXCEPT
        {
            d_vector_lerp(_out, _a, _b, _t, _n);
        }

        // dot, cross and sum: compensated, each sum rounded once from
        // Dot2's or Sum2's pair (S404); their _fast forms as written
        static D_CONSTEXPR_CPP14 Type
        dot(const Type* _a, const Type* _b, std::size_t _n) D_NOEXCEPT
        {
            return d_vector_dot(_a, _b, _n);
        }

        static D_CONSTEXPR_CPP14 Type
        dot_fast(const Type* _a, const Type* _b, std::size_t _n) D_NOEXCEPT
        {
            return d_vector_dot_fast(_a, _b, _n);
        }

        static D_CONSTEXPR_CPP14 void
        cross(Type* _out, const Type* _a, const Type* _b) D_NOEXCEPT
        {
            d_vector_cross(_out, _a, _b);
        }

        static D_CONSTEXPR_CPP14 void
        cross_fast(Type* _out, const Type* _a, const Type* _b) D_NOEXCEPT
        {
            d_vector_cross_fast(_out, _a, _b);
        }

        static D_CONSTEXPR_CPP14 Type
        sum(const Type* _a, std::size_t _n) D_NOEXCEPT
        {
            return d_vector_sum(_a, _n);
        }

        static D_CONSTEXPR_CPP14 Type
        sum_fast(const Type* _a, std::size_t _n) D_NOEXCEPT
        {
            return d_vector_sum_fast(_a, _n);
        }

        static D_CONSTEXPR_CPP14 Type
        product(const Type* _a, std::size_t _n) D_NOEXCEPT
        {
            return d_vector_product(_a, _n);
        }

        static D_CONSTEXPR_CPP14 Type
        (min)(const Type* _a, std::size_t _n) D_NOEXCEPT
        {
            return d_vector_min(_a, _n);
        }

        static D_CONSTEXPR_CPP14 Type
        (max)(const Type* _a, std::size_t _n) D_NOEXCEPT
        {
            return d_vector_max(_a, _n);
        }

        static D_CONSTEXPR_CPP14 Type
        norm_squared(const Type* _a, std::size_t _n) D_NOEXCEPT
        {
            return d_vector_norm_squared(_a, _n);
        }

        static D_CONSTEXPR_CPP14 Type
        distance_squared(const Type* _a, const Type* _b, std::size_t _n)
            D_NOEXCEPT
        {
            return d_vector_distance_squared(_a, _b, _n);
        }

        // the C core's norms, scaled where a sum of squares would leave the
        // range and the same bits where it would not (S256)
        static D_CONSTEXPR_CPP14 Type
        norm(const Type* _a, std::size_t _n) D_NOEXCEPT
        {
            return roots::norm(_a, _n);
        }

        static D_CONSTEXPR_CPP14 Type
        distance(const Type* _a, const Type* _b, std::size_t _n) D_NOEXCEPT
        {
            return roots::distance(_a, _b, _n);
        }

        static D_CONSTEXPR_CPP14 void
        normalize(Type* _out, const Type* _a, std::size_t _n) D_NOEXCEPT
        {
            roots::normalize(_out, _a, _n);
        }

        static D_CONSTEXPR_CPP14 Type
        cos_angle(const Type* _a, const Type* _b, std::size_t _n) D_NOEXCEPT
        {
            return roots::cos_angle(_a, _b, _n);
        }

        static D_CONSTEXPR_CPP14 void
        project(Type*       _out,
                const Type* _a,
                const Type* _onto,
                std::size_t _n) D_NOEXCEPT
        {
            d_vector_project(_out, _a, _onto, _n);
        }

        static D_CONSTEXPR_CPP14 void
        reject(Type*       _out,
               const Type* _a,
               const Type* _from,
               std::size_t _n) D_NOEXCEPT
        {
            d_vector_reject(_out, _a, _from, _n);
        }

        static D_CONSTEXPR_CPP14 bool
        equal(const Type* _a, const Type* _b, std::size_t _n) D_NOEXCEPT
        {
            return d_vector_equal(_a, _b, _n);
        }

        static D_CONSTEXPR_CPP14 bool
        equals(const Type* _a,
               const Type* _b,
               Type        _tolerance,
               std::size_t _n) D_NOEXCEPT
        {
            return d_vector_equals(_a, _b, _tolerance, _n);
        }

        // ---- matrices: row-major arrays, the shape given --------------------

        static D_CONSTEXPR_CPP14 void
        identity(Type* _out, std::size_t _n) D_NOEXCEPT
        {
            d_matrix_identity(_out, _n);
        }

        static D_CONSTEXPR_CPP14 void
        diagonal(Type* _out, const Type* _d, std::size_t _n) D_NOEXCEPT
        {
            d_matrix_diagonal(_out, _d, _n);
        }

        static D_CONSTEXPR_CPP14 void
        row(Type*       _out,
            const Type* _a,
            std::size_t _i,
            std::size_t _cols) D_NOEXCEPT
        {
            d_matrix_row(_out, _a, _i, _cols);
        }

        static D_CONSTEXPR_CPP14 void
        col(Type*       _out,
            const Type* _a,
            std::size_t _j,
            std::size_t _rows,
            std::size_t _cols) D_NOEXCEPT
        {
            d_matrix_col(_out, _a, _j, _rows, _cols);
        }

        static D_CONSTEXPR_CPP14 void
        transpose(Type*       _out,
                  const Type* _a,
                  std::size_t _rows,
                  std::size_t _cols) D_NOEXCEPT
        {
            d_matrix_transpose(_out, _a, _rows, _cols);
        }

        static D_CONSTEXPR_CPP14 void
        multiply(Type*       _out,
                 const Type* _a,
                 const Type* _b,
                 std::size_t _rows,
                 std::size_t _inner,
                 std::size_t _cols) D_NOEXCEPT
        {
            d_matrix_multiply(_out, _a, _b, _rows, _inner, _cols);
        }

        static D_CONSTEXPR_CPP14 void
        multiply_fast(Type*       _out,
                      const Type* _a,
                      const Type* _b,
                      std::size_t _rows,
                      std::size_t _inner,
                      std::size_t _cols) D_NOEXCEPT
        {
            d_matrix_multiply_fast(_out, _a, _b, _rows, _inner, _cols);
        }

        static D_CONSTEXPR_CPP14 void
        multiply_vector(Type*       _out,
                        const Type* _a,
                        const Type* _v,
                        std::size_t _rows,
                        std::size_t _cols) D_NOEXCEPT
        {
            d_matrix_multiply_vector(_out, _a, _v, _rows, _cols);
        }

        static D_CONSTEXPR_CPP14 void
        multiply_vector_fast(Type*       _out,
                             const Type* _a,
                             const Type* _v,
                             std::size_t _rows,
                             std::size_t _cols) D_NOEXCEPT
        {
            d_matrix_multiply_vector_fast(_out, _a, _v, _rows, _cols);
        }

        static D_CONSTEXPR_CPP14 void
        power(Type*       _out,
              Type*       _scratch,
              const Type* _a,
              std::size_t _n,
              std::size_t _exponent) D_NOEXCEPT
        {
            d_matrix_power(_out, _scratch, _a, _n, _exponent);
        }

        static D_CONSTEXPR_CPP14 void
        power_fast(Type*       _out,
                   Type*       _scratch,
                   const Type* _a,
                   std::size_t _n,
                   std::size_t _exponent) D_NOEXCEPT
        {
            d_matrix_power_fast(_out, _scratch, _a, _n, _exponent);
        }

        static D_CONSTEXPR_CPP14 Type
        trace(const Type* _a, std::size_t _n) D_NOEXCEPT
        {
            return d_matrix_trace(_a, _n);
        }

        static D_CONSTEXPR_CPP14 Type
        trace_fast(const Type* _a, std::size_t _n) D_NOEXCEPT
        {
            return d_matrix_trace_fast(_a, _n);
        }

        static D_CONSTEXPR_CPP14 bool
        is_symmetric(const Type* _a, std::size_t _n, Type _tolerance)
            D_NOEXCEPT
        {
            return d_matrix_is_symmetric(_a, _n, _tolerance);
        }

        static D_CONSTEXPR_CPP14 bool
        is_identity(const Type* _a, std::size_t _n, Type _tolerance)
            D_NOEXCEPT
        {
            return d_matrix_is_identity(_a, _n, _tolerance);
        }

        static D_CONSTEXPR_CPP14 Type
        determinant(const Type* _a, Type* _scratch, std::size_t _n)
            D_NOEXCEPT
        {
            return d_matrix_determinant(_a, _scratch, _n);
        }

        static D_CONSTEXPR_CPP14 bool
        inverse(Type*       _out,
                Type*       _scratch,
                const Type* _a,
                std::size_t _n) D_NOEXCEPT
        {
            return d_matrix_inverse(_out, _scratch, _a, _n);
        }

        // solve: the elimination's solution refined with extra precision
        // (S406), _scratch n * n + 2 n entries and _pivots n; solve_fast
        // the elimination alone, _scratch n * n
        static D_CONSTEXPR_CPP14 bool
        solve(Type*        _x,
              Type*        _scratch,
              std::size_t* _pivots,
              const Type*  _a,
              const Type*  _b,
              std::size_t  _n,
              std::size_t  _m) D_NOEXCEPT
        {
            return d_matrix_solve(_x, _scratch, _pivots, _a, _b, _n, _m);
        }

        static D_CONSTEXPR_CPP14 bool
        solve_fast(Type*       _x,
                   Type*       _scratch,
                   const Type* _a,
                   const Type* _b,
                   std::size_t _n,
                   std::size_t _m) D_NOEXCEPT
        {
            return d_matrix_solve_fast(_x, _scratch, _a, _b, _n, _m);
        }

        static D_CONSTEXPR_CPP14 void
        submatrix(Type*       _out,
                  const Type* _a,
                  std::size_t _n,
                  std::size_t _row,
                  std::size_t _col) D_NOEXCEPT
        {
            d_matrix_submatrix(_out, _a, _n, _row, _col);
        }

        static D_CONSTEXPR_CPP14 Type
        cofactor(const Type* _a,
                 Type*       _scratch,
                 std::size_t _n,
                 std::size_t _row,
                 std::size_t _col) D_NOEXCEPT
        {
            return d_matrix_cofactor(_a, _scratch, _n, _row, _col);
        }

        static D_CONSTEXPR_CPP14 void
        cofactor_matrix(Type*       _out,
                        const Type* _a,
                        Type*       _scratch,
                        std::size_t _n,
                        bool        _adjugate) D_NOEXCEPT
        {
            d_matrix_cofactor_matrix(_out, _a, _scratch, _n, _adjugate);
        }

        static D_CONSTEXPR_CPP14 void
        rotation_2d(Type* _out, Type _c, Type _s) D_NOEXCEPT
        {
            d_matrix_rotation_2d(_out, _c, _s);
        }

        static D_CONSTEXPR_CPP14 void
        rotation_3d(Type* _out, std::size_t _axis, Type _c, Type _s)
            D_NOEXCEPT
        {
            d_matrix_rotation_3d(_out, _axis, _c, _s);
        }

        static D_CONSTEXPR_CPP14 void
        rotation_axis(Type* _out, const Type* _k, Type _c, Type _s) D_NOEXCEPT
        {
            d_matrix_rotation_axis(_out, _k, _c, _s);
        }

        // ---- quaternions: arrays [x, y, z, w] ------------------------------
        // The C core's accurate forms (S276): the algebra and the rotations
        // constant expressions from C++14; what takes a root alone in the
        // form the level allows, as sqrt, the two bodies' bits the same;
        // slerp, exp, log, sqrt and pow the pure bodies at every level, the
        // accurate ones, constant expressions from C++14; the _fast forms
        // the former formulas, for a renderer.

        static D_CONSTEXPR_CPP14 void
        quat_multiply(Type* _out, const Type* _a, const Type* _b) D_NOEXCEPT
        {
            d_quaternion_multiply(_out, _a, _b);
        }

        static D_CONSTEXPR_CPP14 void
        quat_multiply_fast(Type* _out, const Type* _a, const Type* _b)
            D_NOEXCEPT
        {
            d_quaternion_multiply_fast(_out, _a, _b);
        }

        static D_CONSTEXPR_CPP14 void
        quat_conjugate(Type* _out, const Type* _q) D_NOEXCEPT
        {
            d_quaternion_conjugate(_out, _q);
        }

        static D_CONSTEXPR_CPP14 void
        quat_inverse(Type* _out, const Type* _q) D_NOEXCEPT
        {
            d_quaternion_inverse(_out, _q);
        }

        static D_CONSTEXPR_CPP14 void
        quat_divide(Type* _out, const Type* _a, const Type* _b) D_NOEXCEPT
        {
            d_quaternion_divide(_out, _a, _b);
        }

        static D_CONSTEXPR_CPP14 void
        quat_left_divide(Type* _out, const Type* _a, const Type* _b)
            D_NOEXCEPT
        {
            d_quaternion_left_divide(_out, _a, _b);
        }

        static D_CONSTEXPR_CPP14 void
        quat_rotate(Type* _out, const Type* _q, const Type* _v) D_NOEXCEPT
        {
            d_quaternion_rotate(_out, _q, _v);
        }

        static D_CONSTEXPR_CPP14 void
        quat_rotate_fast(Type* _out, const Type* _q, const Type* _v)
            D_NOEXCEPT
        {
            d_quaternion_rotate_fast(_out, _q, _v);
        }

        static D_CONSTEXPR_CPP14 void
        quat_to_matrix3(Type* _out, const Type* _q) D_NOEXCEPT
        {
            d_quaternion_to_matrix3(_out, _q);
        }

        static D_CONSTEXPR_CPP14 void
        quat_to_matrix3_fast(Type* _out, const Type* _q) D_NOEXCEPT
        {
            d_quaternion_to_matrix3_fast(_out, _q);
        }

        static D_CONSTEXPR_CPP14 void
        quat_to_matrix4(Type* _out, const Type* _q) D_NOEXCEPT
        {
            d_quaternion_to_matrix4(_out, _q);
        }

        static D_CONSTEXPR_CPP14 void
        quat_to_matrix4_fast(Type* _out, const Type* _q) D_NOEXCEPT
        {
            d_quaternion_to_matrix4_fast(_out, _q);
        }

        // the reciprocal square root, the C library's, at run time
        static void
        quat_normalize_fast(Type* _out, const Type* _q) D_NOEXCEPT
        {
            d_quaternion_normalize_fast(_out, _q);
        }

        // the pure bodies of what takes a sine or a cosine: the accurate ones
        static D_CONSTEXPR_CPP14 void
        quat_slerp(Type*       _out,
                   const Type* _a,
                   const Type* _b,
                   Type        _t) D_NOEXCEPT
        {
            d_internal_quaternion_slerp_pure(_out, _a, _b, _t);
        }

        static D_CONSTEXPR_CPP14 void
        quat_exp(Type* _out, const Type* _q) D_NOEXCEPT
        {
            d_internal_quaternion_exp_pure(_out, _q);
        }

        static D_CONSTEXPR_CPP14 void
        quat_log(Type* _out, const Type* _q) D_NOEXCEPT
        {
            d_internal_quaternion_log_pure(_out, _q);
        }

        static D_CONSTEXPR_CPP14 void
        quat_sqrt(Type* _out, const Type* _q) D_NOEXCEPT
        {
            d_internal_quaternion_sqrt_pure(_out, _q);
        }

        static D_CONSTEXPR_CPP14 void
        quat_pow(Type* _out, const Type* _q, Type _p) D_NOEXCEPT
        {
            d_internal_quaternion_pow_pure(_out, _q, _p);
        }

        // what takes a root alone, and the sines' library bodies, by level:
        // the root's two bodies the same bits, the sines' the C library's at
        // run time, constant expressions from C++20
#if D_MATH_CONSTANT_EVALUATION
        static constexpr Type
        quat_norm(const Type* _q) noexcept
        {
            if (std::is_constant_evaluated())
            {
                return d_internal_quaternion_norm_pure(_q);
            }

            return d_quaternion_norm(_q);
        }

        static constexpr void
        quat_normalize(Type* _out, const Type* _q) noexcept
        {
            if (std::is_constant_evaluated())
            {
                d_internal_quaternion_normalize_pure(_out, _q);
            }
            else
            {
                d_quaternion_normalize(_out, _q);
            }
        }

        static constexpr void
        quat_from_matrix3(Type* _out, const Type* _m) noexcept
        {
            if (std::is_constant_evaluated())
            {
                d_internal_quaternion_from_matrix3_pure(_out, _m);
            }
            else
            {
                d_quaternion_from_matrix3(_out, _m);
            }
        }

        static constexpr void
        quat_from_two_vectors(Type*       _out,
                              const Type* _a,
                              const Type* _b) noexcept
        {
            if (std::is_constant_evaluated())
            {
                d_internal_quaternion_from_two_vectors_pure(_out, _a, _b);
            }
            else
            {
                d_quaternion_from_two_vectors(_out, _a, _b);
            }
        }

        static constexpr void
        quat_nlerp(Type*       _out,
                   const Type* _a,
                   const Type* _b,
                   Type        _t) noexcept
        {
            if (std::is_constant_evaluated())
            {
                d_internal_quaternion_nlerp_pure(_out, _a, _b, _t);
            }
            else
            {
                d_quaternion_nlerp(_out, _a, _b, _t);
            }
        }

        static constexpr void
        quat_from_axis_angle(Type*       _out,
                             const Type* _axis,
                             Type        _angle) noexcept
        {
            if (std::is_constant_evaluated())
            {
                d_internal_quaternion_from_axis_angle_pure(_out, _axis, _angle);
            }
            else
            {
                d_quaternion_from_axis_angle(_out, _axis, _angle);
            }
        }

        static constexpr void
        quat_from_unit_axis_angle(Type*       _out,
                                  const Type* _axis,
                                  Type        _angle) noexcept
        {
            if (std::is_constant_evaluated())
            {
                d_internal_quaternion_from_unit_axis_angle_pure(_out, _axis,
                                                                _angle);
            }
            else
            {
                d_quaternion_from_unit_axis_angle(_out, _axis, _angle);
            }
        }

        static constexpr void
        quat_slerp_fast(Type*       _out,
                        const Type* _a,
                        const Type* _b,
                        Type        _t) noexcept
        {
            if (std::is_constant_evaluated())
            {
                d_internal_quaternion_slerp_pure(_out, _a, _b, _t);
            }
            else
            {
                d_quaternion_slerp(_out, _a, _b, _t);
            }
        }
#else
#if D_MATH_CONSTANT_KERNELS
        static constexpr Type
        quat_norm(const Type* _q) noexcept
        {
            return d_internal_quaternion_norm_pure(_q);
        }

        static constexpr void
        quat_normalize(Type* _out, const Type* _q) noexcept
        {
            d_internal_quaternion_normalize_pure(_out, _q);
        }

        static constexpr void
        quat_from_matrix3(Type* _out, const Type* _m) noexcept
        {
            d_internal_quaternion_from_matrix3_pure(_out, _m);
        }

        static constexpr void
        quat_from_two_vectors(Type*       _out,
                              const Type* _a,
                              const Type* _b) noexcept
        {
            d_internal_quaternion_from_two_vectors_pure(_out, _a, _b);
        }

        static constexpr void
        quat_nlerp(Type*       _out,
                   const Type* _a,
                   const Type* _b,
                   Type        _t) noexcept
        {
            d_internal_quaternion_nlerp_pure(_out, _a, _b, _t);
        }
#else
        static Type
        quat_norm(const Type* _q) D_NOEXCEPT
        {
            return d_quaternion_norm(_q);
        }

        static void
        quat_normalize(Type* _out, const Type* _q) D_NOEXCEPT
        {
            d_quaternion_normalize(_out, _q);
        }

        static void
        quat_from_matrix3(Type* _out, const Type* _m) D_NOEXCEPT
        {
            d_quaternion_from_matrix3(_out, _m);
        }

        static void
        quat_from_two_vectors(Type*       _out,
                              const Type* _a,
                              const Type* _b) D_NOEXCEPT
        {
            d_quaternion_from_two_vectors(_out, _a, _b);
        }

        static void
        quat_nlerp(Type*       _out,
                   const Type* _a,
                   const Type* _b,
                   Type        _t) D_NOEXCEPT
        {
            d_quaternion_nlerp(_out, _a, _b, _t);
        }
#endif  // D_MATH_CONSTANT_KERNELS

        static void
        quat_from_axis_angle(Type*       _out,
                             const Type* _axis,
                             Type        _angle) D_NOEXCEPT
        {
            d_quaternion_from_axis_angle(_out, _axis, _angle);
        }

        static void
        quat_from_unit_axis_angle(Type*       _out,
                                  const Type* _axis,
                                  Type        _angle) D_NOEXCEPT
        {
            d_quaternion_from_unit_axis_angle(_out, _axis, _angle);
        }

        static void
        quat_slerp_fast(Type*       _out,
                        const Type* _a,
                        const Type* _b,
                        Type        _t) D_NOEXCEPT
        {
            d_quaternion_slerp(_out, _a, _b, _t);
        }
#endif  // D_MATH_CONSTANT_EVALUATION
    };

NS_END  // internal

// 2.4    The generic path
//------------------------------------------------------------------------------
// The same operations in Type's own arithmetic, in the subframework's former
// expressions; a root is taken through double, as it always was.
NS_INTERNAL

    template<typename Type>
    struct linalg_kernel<Type, 0>
    {
        typedef number_traits<Type>                  traits;
        typedef typename traits::magnitude_type      magnitude;
        typedef double                               root_type;
        typedef linalg_elementary<double>            roots;

        // a scalar to the root type and back: through double, by the type's
        // traits (number_traits.hpp).
        static D_CONSTEXPR_CPP14 double
        to_root(const Type& _x)
        {
            return traits::to_double(_x);
        }

        static D_CONSTEXPR_CPP14 Type
        from_root(double _x)
        {
            return traits::from_double(_x);
        }

        static D_CONSTEXPR_CPP14 void
        fill(Type* _out, std::size_t _n, Type _value)
        {
            for (std::size_t i = 0; i < _n; ++i)
            {
                _out[i] = _value;
            }
        }

        static D_CONSTEXPR_CPP14 void
        add(Type* _out, const Type* _a, const Type* _b, std::size_t _n)
        {
            for (std::size_t i = 0; i < _n; ++i)
            {
                _out[i] = _a[i] + _b[i];
            }
        }

        static D_CONSTEXPR_CPP14 void
        sub(Type* _out, const Type* _a, const Type* _b, std::size_t _n)
        {
            for (std::size_t i = 0; i < _n; ++i)
            {
                _out[i] = _a[i] - _b[i];
            }
        }

        static D_CONSTEXPR_CPP14 void
        scale(Type* _out, const Type* _a, Type _s, std::size_t _n)
        {
            for (std::size_t i = 0; i < _n; ++i)
            {
                _out[i] = _a[i] * _s;
            }
        }

        static D_CONSTEXPR_CPP14 void
        divide(Type* _out, const Type* _a, Type _s, std::size_t _n)
        {
            for (std::size_t i = 0; i < _n; ++i)
            {
                _out[i] = _a[i] / _s;
            }
        }

        static D_CONSTEXPR_CPP14 void
        negate(Type* _out, const Type* _a, std::size_t _n)
        {
            for (std::size_t i = 0; i < _n; ++i)
            {
                _out[i] = -_a[i];
            }
        }

        static D_CONSTEXPR_CPP14 void
        hadamard(Type* _out, const Type* _a, const Type* _b, std::size_t _n)
        {
            for (std::size_t i = 0; i < _n; ++i)
            {
                _out[i] = _a[i] * _b[i];
            }
        }

        static D_CONSTEXPR_CPP14 void
        lerp(Type*       _out,
             const Type* _a,
             const Type* _b,
             Type        _t,
             std::size_t _n)
        {
            const Type keep = traits::one() - _t;

            for (std::size_t i = 0; i < _n; ++i)
            {
                _out[i] = (_a[i] * keep) + (_b[i] * _t);
            }
        }

        // dot, sum, the products and the trace: linalg_sums's, for
        // math::complex<T> compensated (S411), for every other type the
        // formula as written; their _fast forms that formula, and
        // cross_fast cross's
        static D_CONSTEXPR_CPP14 Type
        dot(const Type* _a, const Type* _b, std::size_t _n)
        {
            return linalg_sums<Type>::dot(_a, 1, _b, 1, _n);
        }

        static D_CONSTEXPR_CPP14 Type
        dot_fast(const Type* _a, const Type* _b, std::size_t _n)
        {
            Type acc = traits::zero();

            for (std::size_t i = 0; i < _n; ++i)
            {
                acc += _a[i] * _b[i];
            }

            return acc;
        }

        static D_CONSTEXPR_CPP14 void
        cross(Type* _out, const Type* _a, const Type* _b)
        {
            const Type x = (_a[1] * _b[2]) - (_a[2] * _b[1]);
            const Type y = (_a[2] * _b[0]) - (_a[0] * _b[2]);
            const Type z = (_a[0] * _b[1]) - (_a[1] * _b[0]);

            _out[0] = x;
            _out[1] = y;
            _out[2] = z;
        }

        static D_CONSTEXPR_CPP14 void
        cross_fast(Type* _out, const Type* _a, const Type* _b)
        {
            cross(_out, _a, _b);
        }

        static D_CONSTEXPR_CPP14 Type
        sum(const Type* _a, std::size_t _n)
        {
            return linalg_sums<Type>::sum(_a, 1, _n);
        }

        static D_CONSTEXPR_CPP14 Type
        sum_fast(const Type* _a, std::size_t _n)
        {
            Type acc = traits::zero();

            for (std::size_t i = 0; i < _n; ++i)
            {
                acc += _a[i];
            }

            return acc;
        }

        static D_CONSTEXPR_CPP14 Type
        product(const Type* _a, std::size_t _n)
        {
            Type acc = traits::one();

            for (std::size_t i = 0; i < _n; ++i)
            {
                acc *= _a[i];
            }

            return acc;
        }

        static D_CONSTEXPR_CPP14 Type
        (min)(const Type* _a, std::size_t _n)
        {
            Type m = _a[0];

            for (std::size_t i = 1; i < _n; ++i)
            {
                if (_a[i] < m)
                {
                    m = _a[i];
                }
            }

            return m;
        }

        static D_CONSTEXPR_CPP14 Type
        (max)(const Type* _a, std::size_t _n)
        {
            Type m = _a[0];

            for (std::size_t i = 1; i < _n; ++i)
            {
                if (_a[i] > m)
                {
                    m = _a[i];
                }
            }

            return m;
        }

        // norm_squared, distance_squared: the sums of the moduli squared,
        // number_modulus_squared's (number_traits.hpp), which is x * x for
        // a number of a real value, so a dot product with itself there; a
        // type that holds numbers of no real value overloads it (S355).
        static D_CONSTEXPR_CPP14 Type
        norm_squared(const Type* _a, std::size_t _n)
        {
            Type acc = traits::zero();

            // in order, from 0
            for (std::size_t i = 0; i < _n; ++i)
            {
                acc += number_modulus_squared(_a[i]);
            }

            return acc;
        }

        static D_CONSTEXPR_CPP14 Type
        distance_squared(const Type* _a, const Type* _b, std::size_t _n)
        {
            Type acc = traits::zero();

            for (std::size_t i = 0; i < _n; ++i)
            {
                const Type d = _a[i] - _b[i];

                acc += number_modulus_squared(d);
            }

            return acc;
        }

        static D_CONSTEXPR_CPP14 Type
        norm(const Type* _a, std::size_t _n)
        {
            return traits::sqrt(norm_squared(_a, _n));
        }

        static D_CONSTEXPR_CPP14 Type
        distance(const Type* _a, const Type* _b, std::size_t _n)
        {
            return traits::sqrt(distance_squared(_a, _b, _n));
        }

        // normalize: over the norm; the zero vector stays zero.
        static D_CONSTEXPR_CPP14 void
        normalize(Type* _out, const Type* _a, std::size_t _n)
        {
            const Type n = norm(_a, _n);

            if (n > traits::zero())
            {
                divide(_out, _a, n, _n);
            }
            else
            {
                fill(_out, _n, traits::zero());
            }
        }

        // cos_angle: the dot product over the norms' product; 0 where either
        // is zero.
        static D_CONSTEXPR_CPP14 Type
        cos_angle(const Type* _a, const Type* _b, std::size_t _n)
        {
            const Type d = norm(_a, _n) * norm(_b, _n);

            return (d > traits::zero()) ? (dot(_a, _b, _n) / d)
                                        : traits::zero();
        }

        static D_CONSTEXPR_CPP14 void
        project(Type*       _out,
                const Type* _a,
                const Type* _onto,
                std::size_t _n)
        {
            const Type d = norm_squared(_onto, _n);

            // onto the zero vector there is nothing to project
            if (d > traits::zero())
            {
                scale(_out, _onto, dot(_a, _onto, _n) / d, _n);
            }
            else
            {
                fill(_out, _n, traits::zero());
            }
        }

        static D_CONSTEXPR_CPP14 void
        reject(Type*       _out,
               const Type* _a,
               const Type* _from,
               std::size_t _n)
        {
            const Type d     = norm_squared(_from, _n);
            const Type ratio = (d > traits::zero())
                                   ? (dot(_a, _from, _n) / d)
                                   : traits::zero();

            for (std::size_t i = 0; i < _n; ++i)
            {
                _out[i] = _a[i] - (_from[i] * ratio);
            }
        }

        static D_CONSTEXPR_CPP14 bool
        equal(const Type* _a, const Type* _b, std::size_t _n)
        {
            for (std::size_t i = 0; i < _n; ++i)
            {
                if (!(_a[i] == _b[i]))
                {
                    return false;
                }
            }

            return true;
        }

        static D_CONSTEXPR_CPP14 bool
        equals(const Type*      _a,
               const Type*      _b,
               const magnitude& _tolerance,
               std::size_t      _n)
        {
            for (std::size_t i = 0; i < _n; ++i)
            {
                if (traits::magnitude(_a[i] - _b[i]) > _tolerance)
                {
                    return false;
                }
            }

            return true;
        }

        // ---- matrices: row-major arrays, the shape given --------------------

        static D_CONSTEXPR_CPP14 void
        identity(Type* _out, std::size_t _n)
        {
            fill(_out, _n * _n, traits::zero());

            for (std::size_t i = 0; i < _n; ++i)
            {
                _out[(i * _n) + i] = traits::one();
            }
        }

        static D_CONSTEXPR_CPP14 void
        diagonal(Type* _out, const Type* _d, std::size_t _n)
        {
            fill(_out, _n * _n, traits::zero());

            for (std::size_t i = 0; i < _n; ++i)
            {
                _out[(i * _n) + i] = _d[i];
            }
        }

        static D_CONSTEXPR_CPP14 void
        row(Type*       _out,
            const Type* _a,
            std::size_t _i,
            std::size_t _cols)
        {
            for (std::size_t j = 0; j < _cols; ++j)
            {
                _out[j] = _a[(_i * _cols) + j];
            }
        }

        static D_CONSTEXPR_CPP14 void
        col(Type*       _out,
            const Type* _a,
            std::size_t _j,
            std::size_t _rows,
            std::size_t _cols)
        {
            for (std::size_t i = 0; i < _rows; ++i)
            {
                _out[i] = _a[(i * _cols) + _j];
            }
        }

        static D_CONSTEXPR_CPP14 void
        transpose(Type*       _out,
                  const Type* _a,
                  std::size_t _rows,
                  std::size_t _cols)
        {
            for (std::size_t i = 0; i < _rows; ++i)
            {
                for (std::size_t j = 0; j < _cols; ++j)
                {
                    _out[(j * _rows) + i] = _a[(i * _cols) + j];
                }
            }
        }

        static D_CONSTEXPR_CPP14 void
        multiply(Type*       _out,
                 const Type* _a,
                 const Type* _b,
                 std::size_t _rows,
                 std::size_t _inner,
                 std::size_t _cols)
        {
            for (std::size_t i = 0; i < _rows; ++i)
            {
                for (std::size_t j = 0; j < _cols; ++j)
                {
                    _out[(i * _cols) + j] =
                        linalg_sums<Type>::dot(_a + (i * _inner), 1, _b + j,
                                               _cols, _inner);
                }
            }
        }

        static D_CONSTEXPR_CPP14 void
        multiply_vector(Type*       _out,
                        const Type* _a,
                        const Type* _v,
                        std::size_t _rows,
                        std::size_t _cols)
        {
            for (std::size_t i = 0; i < _rows; ++i)
            {
                _out[i] = dot(_a + (i * _cols), _v, _cols);
            }
        }

        static D_CONSTEXPR_CPP14 void
        multiply_fast(Type*       _out,
                      const Type* _a,
                      const Type* _b,
                      std::size_t _rows,
                      std::size_t _inner,
                      std::size_t _cols)
        {
            for (std::size_t i = 0; i < _rows; ++i)
            {
                for (std::size_t j = 0; j < _cols; ++j)
                {
                    Type acc = traits::zero();

                    for (std::size_t k = 0; k < _inner; ++k)
                    {
                        acc += _a[(i * _inner) + k] * _b[(k * _cols) + j];
                    }

                    _out[(i * _cols) + j] = acc;
                }
            }
        }

        static D_CONSTEXPR_CPP14 void
        multiply_vector_fast(Type*       _out,
                             const Type* _a,
                             const Type* _v,
                             std::size_t _rows,
                             std::size_t _cols)
        {
            for (std::size_t i = 0; i < _rows; ++i)
            {
                _out[i] = dot_fast(_a + (i * _cols), _v, _cols);
            }
        }

        // power: by squaring, as the C core's d_matrix_power: the power begun
        // as _a at the exponent's highest bit, and at each bit below it
        // squared, then multiplied by _a on the left where the bit is 1;
        // the identity for 0.
        static D_CONSTEXPR_CPP14 void
        power(Type*       _out,
              Type*       _scratch,
              const Type* _a,
              std::size_t _n,
              std::size_t _exponent)
        {
            power_by(_out, _scratch, _a, _n, _exponent, false);
        }

        // power_by: the power by squaring, each product multiply's, or
        // where _fast multiply_fast's
        static D_CONSTEXPR_CPP14 void
        power_by(Type*       _out,
                 Type*       _scratch,
                 const Type* _a,
                 std::size_t _n,
                 std::size_t _exponent,
                 bool        _fast)
        {
            std::size_t top = 1;

            // the identity, for 0
            if (_exponent == 0)
            {
                identity(_out,
                         _n);

                return;
            }

            // the exponent's highest bit; the power begun as _a; each bit
            // below it
            while (top <= (_exponent / 2))
            {
                top *= 2;
            }

            for (std::size_t i = 0; i < (_n * _n); ++i)
            {
                _out[i] = _a[i];
            }

            for (std::size_t bit = (top / 2); bit > 0; bit /= 2)
            {
                if (_fast)
                {
                    multiply_fast(_scratch, _out, _out, _n, _n, _n);
                }
                else
                {
                    multiply(_scratch, _out, _out, _n, _n, _n);
                }

                for (std::size_t i = 0; i < (_n * _n); ++i)
                {
                    _out[i] = _scratch[i];
                }

                if ((_exponent & bit) != 0)
                {
                    if (_fast)
                    {
                        multiply_fast(_scratch, _a, _out, _n, _n, _n);
                    }
                    else
                    {
                        multiply(_scratch, _a, _out, _n, _n, _n);
                    }

                    for (std::size_t i = 0; i < (_n * _n); ++i)
                    {
                        _out[i] = _scratch[i];
                    }
                }
            }
        }

        static D_CONSTEXPR_CPP14 Type
        trace(const Type* _a, std::size_t _n)
        {
            return linalg_sums<Type>::sum(_a, _n + 1, _n);
        }

        static D_CONSTEXPR_CPP14 void
        power_fast(Type*       _out,
                   Type*       _scratch,
                   const Type* _a,
                   std::size_t _n,
                   std::size_t _exponent)
        {
            power_by(_out, _scratch, _a, _n, _exponent, true);
        }

        static D_CONSTEXPR_CPP14 Type
        trace_fast(const Type* _a, std::size_t _n)
        {
            Type acc = traits::zero();

            for (std::size_t i = 0; i < _n; ++i)
            {
                acc += _a[(i * _n) + i];
            }

            return acc;
        }

        static D_CONSTEXPR_CPP14 bool
        is_symmetric(const Type*      _a,
                     std::size_t      _n,
                     const magnitude& _tolerance)
        {
            for (std::size_t i = 0; i < _n; ++i)
            {
                for (std::size_t j = i + 1; j < _n; ++j)
                {
                    const Type d = _a[(i * _n) + j] - _a[(j * _n) + i];

                    if (traits::magnitude(d) > _tolerance)
                    {
                        return false;
                    }
                }
            }

            return true;
        }

        static D_CONSTEXPR_CPP14 bool
        is_identity(const Type*      _a,
                    std::size_t      _n,
                    const magnitude& _tolerance)
        {
            for (std::size_t i = 0; i < _n; ++i)
            {
                for (std::size_t j = 0; j < _n; ++j)
                {
                    const Type d =
                        _a[(i * _n) + j] - ((i == j) ? traits::one()
                                                     : traits::zero());

                    if (traits::magnitude(d) > _tolerance)
                    {
                        return false;
                    }
                }
            }

            return true;
        }

        // ---- the square algebra, in the subframework's former expressions -

        // determinant: Bareiss's fraction-free elimination, exact where
        // Type is, a row swapped in only for an exact zero pivot; or, for a
        // type linalg_by_lu names, LU with partial pivoting by magnitude.
        static D_CONSTEXPR_CPP14 Type
        determinant(const Type* _a, Type* _scratch, std::size_t _n)
        {
            return determinant_by(_a,
                                  _scratch,
                                  _n,
                                  linalg_method<linalg_by_lu<Type>::value>());
        }

        // inverse: Gauss-Jordan with partial pivoting, the pivot the first
        // entry of largest magnitude at or below the diagonal; each row
        // operation a product on the left, the pivot row divided by its
        // pivot on the left (over it, where products commute), each other
        // row less its entry times the pivot row - so that it holds where
        // products do not commute, for quaternions (S269).
        static D_CONSTEXPR_CPP14 bool
        inverse(Type*       _out,
                Type*       _scratch,
                const Type* _a,
                std::size_t _n)
        {
            for (std::size_t k = 0; k < (_n * _n); ++k)
            {
                _scratch[k] = _a[k];
            }

            identity(_out, _n);

            for (std::size_t col = 0; col < _n; ++col)
            {
                const std::size_t pivot = pivot_of(_scratch, _n, _n, col);

                // no pivot: singular
                if (_scratch[(pivot * _n) + col] == traits::zero())
                {
                    fill(_out, _n * _n, traits::zero());

                    return false;
                }

                if (pivot != col)
                {
                    swap_rows(_scratch, _n, col, pivot);
                    swap_rows(_out, _n, col, pivot);
                }

                const Type d = _scratch[(col * _n) + col];

                for (std::size_t c = 0; c < _n; ++c)
                {
                    _scratch[(col * _n) + c] =
                        over_left(d, _scratch[(col * _n) + c]);
                    _out[(col * _n) + c] = over_left(d, _out[(col * _n) + c]);
                }

                for (std::size_t r = 0; r < _n; ++r)
                {
                    if (r != col)
                    {
                        const Type f = _scratch[(r * _n) + col];

                        for (std::size_t c = 0; c < _n; ++c)
                        {
                            _scratch[(r * _n) + c] =
                                _scratch[(r * _n) + c] -
                                (f * _scratch[(col * _n) + c]);
                            _out[(r * _n) + c] =
                                _out[(r * _n) + c] - (f * _out[(col * _n) + c]);
                        }
                    }
                }
            }

            return true;
        }

        // solve_fast: X with A X = B, A n by n and B n by _m, true; or, for
        // a singular A, the zero matrix and false. Gaussian elimination of
        // [A | B] with partial pivoting by magnitude, then back-substitution
        // (S257): each row below less its multiplier times the pivot row,
        // the multiplier the entry over the pivot on the right, each
        // unknown its row's remainder over the pivot on the left - products
        // kept in their order, so that it holds where they do not commute.
        // _scratch holds n * n entries; neither it nor _x may be _a or _b.
        // An exact A and B give the exact X that inverse(A) B does, at
        // about a third of the products. For math::complex<T>,
        // complex_matrix.h's d_complex_matrix_solve_fast, bit for bit, where
        // the family is evaluated in its own type.
        static D_CONSTEXPR_CPP14 bool
        solve_fast(Type*       _x,
                   Type*       _scratch,
                   const Type* _a,
                   const Type* _b,
                   std::size_t _n,
                   std::size_t _m)
        {
            for (std::size_t k = 0; k < (_n * _n); ++k)
            {
                _scratch[k] = _a[k];
            }

            for (std::size_t k = 0; k < (_n * _m); ++k)
            {
                _x[k] = _b[k];
            }

            // elimination: [A | B] to [U | Y]
            for (std::size_t col = 0; col < _n; ++col)
            {
                const std::size_t pivot = pivot_of(_scratch, _n, _n, col);

                // no pivot: singular
                if (_scratch[(pivot * _n) + col] == traits::zero())
                {
                    fill(_x, _n * _m, traits::zero());

                    return false;
                }

                if (pivot != col)
                {
                    swap_rows(_scratch, _n, col, pivot);
                    swap_rows(_x, _m, col, pivot);
                }

                for (std::size_t r = col + 1; r < _n; ++r)
                {
                    const Type f = over_right(_scratch[(r * _n) + col],
                                              _scratch[(col * _n) + col]);

                    for (std::size_t c = col + 1; c < _n; ++c)
                    {
                        _scratch[(r * _n) + c] =
                            _scratch[(r * _n) + c] -
                            (f * _scratch[(col * _n) + c]);
                    }

                    for (std::size_t c = 0; c < _m; ++c)
                    {
                        _x[(r * _m) + c] =
                            _x[(r * _m) + c] - (f * _x[(col * _m) + c]);
                    }
                }
            }

            // back-substitution, column by column of B, the last row first
            for (std::size_t k = 0; k < _m; ++k)
            {
                for (std::size_t i = _n; i-- > 0; )
                {
                    Type s = _x[(i * _m) + k];

                    for (std::size_t j = i + 1; j < _n; ++j)
                    {
                        s = s - (_scratch[(i * _n) + j] * _x[(j * _m) + k]);
                    }

                    _x[(i * _m) + k] = over_left(_scratch[(i * _n) + i], s);
                }
            }

            return true;
        }

        // solve: the C core's arguments, _scratch n * n + 2 n entries and
        // _pivots n. For math::complex<T>, LU's solution refined with extra
        // precision as complex_matrix.h's d_complex_matrix_solve refines it,
        // bit for bit (solve_by, S411); for any other type solve_fast, which an
        // exact type needs no refinement of and the others have no wider sum to
        // refine with (S406).
        static D_CONSTEXPR_CPP14 bool
        solve(Type*        _x,
              Type*        _scratch,
              std::size_t* _pivots,
              const Type*  _a,
              const Type*  _b,
              std::size_t  _n,
              std::size_t  _m)
        {
            return solve_by(_x, _scratch, _pivots, _a, _b, _n, _m,
                            linalg_method<linalg_by_lu<Type>::value>());
        }

        static D_CONSTEXPR_CPP14 bool
        solve_by(Type*        _x,
                 Type*        _scratch,
                 std::size_t* _pivots,
                 const Type*  _a,
                 const Type*  _b,
                 std::size_t  _n,
                 std::size_t  _m,
                 linalg_method<0>)
        {
            (void)_pivots;

            return solve_fast(_x, _scratch, _a, _b, _n, _m);
        }

        // solve_by (LU, refined)
        //   d_complex_matrix_solve's steps: A factored with partial pivoting
        // into _scratch's first n * n entries (factor), the interchanges in
        // _pivots; each column of B gathered into X's column as the factors'
        // rows order it and solved there (substitute); then, where A, the
        // column and its solution are finite, refined (refine), the tail and
        // the correction in _scratch's last 2 n entries.
        static D_CONSTEXPR_CPP14 bool
        solve_by(Type*        _x,
                 Type*        _scratch,
                 std::size_t* _pivots,
                 const Type*  _a,
                 const Type*  _b,
                 std::size_t  _n,
                 std::size_t  _m,
                 linalg_method<1>)
        {
            typedef linalg_sums<Type> sums;

            Type* const tail = _scratch + (_n * _n);
            Type* const fix  = tail + _n;
            const bool  a_ok = sums::finite(_a, 1, _n * _n);

            for (std::size_t k = 0; k < (_n * _n); ++k)
            {
                _scratch[k] = _a[k];
            }

            // singular: the zero matrix
            if (factor(_scratch, _pivots, _n))
            {
                fill(_x, _n * _m, traits::zero());

                return false;
            }

            // each column: gathered, solved by the factors, refined
            for (std::size_t col = 0; col < _m; ++col)
            {
                Type* const x = _x + col;

                for (std::size_t i = 0; i < _n; ++i)
                {
                    x[i * _m] = _b[(_pivots[i] * _m) + col];
                }

                substitute(_scratch, _n, x, _m);

                // finite throughout: refined
                if ( (a_ok)                            &&
                     (sums::finite(_b + col, _m, _n))  &&
                     (sums::finite(x, _m, _n)) )
                {
                    refine(x, _m, tail, fix, _a, _b + col, _m, _scratch,
                           _pivots, _n);
                }
            }

            return true;
        }

        // factor
        //   true where _lu, A, has a column with no pivot; else false, and
        // _lu its LU factors with partial pivoting as d_complex_matrix_lu makes
        // them:
        // each column's pivot its entry of largest magnitude at or below the
        // diagonal, the first among equals, the rows swapped whole and
        // _perm[i] the row of A that row i came from; each row below less
        // its multiplier, kept in L's place, times the pivot row.
        static D_CONSTEXPR_CPP14 bool
        factor(Type* _lu, std::size_t* _perm, std::size_t _n)
        {
            bool singular = false;

            for (std::size_t i = 0; i < _n; ++i)
            {
                _perm[i] = i;
            }

            // each column in turn: its pivot, then the rows below it
            for (std::size_t col = 0; col < _n; ++col)
            {
                const std::size_t pivot = pivot_of(_lu, _n, _n, col);

                // a zero column: singular, and nothing to eliminate
                if (_lu[(pivot * _n) + col] == traits::zero())
                {
                    singular = true;

                    continue;
                }

                // the pivot row up, and its origin
                if (pivot != col)
                {
                    const std::size_t t = _perm[col];

                    swap_rows(_lu, _n, col, pivot);
                    _perm[col]   = _perm[pivot];
                    _perm[pivot] = t;
                }

                const Type p = _lu[(col * _n) + col];

                // the rows below less their multiples of it
                for (std::size_t r = col + 1; r < _n; ++r)
                {
                    const Type f = over_right(_lu[(r * _n) + col], p);

                    _lu[(r * _n) + col] = f;

                    for (std::size_t c = col + 1; c < _n; ++c)
                    {
                        _lu[(r * _n) + c] = _lu[(r * _n) + c] -
                                            (f * _lu[(col * _n) + c]);
                    }
                }
            }

            return singular;
        }

        // substitute
        //   _x, n entries _sx apart, a right-hand side already in the
        // factors' row order, solved in place by _lu: forward through L, its
        // diagonal 1, then back through U, the last row first - each step
        // d_complex_matrix_lu_solve's.
        static D_CONSTEXPR_CPP14 void
        substitute(const Type* _lu, std::size_t _n, Type* _x, std::size_t _sx)
        {
            // forward: y over x
            for (std::size_t i = 0; i < _n; ++i)
            {
                Type s = _x[i * _sx];

                for (std::size_t k = 0; k < i; ++k)
                {
                    s = s - (_lu[(i * _n) + k] * _x[k * _sx]);
                }

                _x[i * _sx] = s;
            }

            // back: x over y, the last row first
            for (std::size_t i = _n; i-- > 0; )
            {
                Type s = _x[i * _sx];

                for (std::size_t k = i + 1; k < _n; ++k)
                {
                    s = s - (_lu[(i * _n) + k] * _x[k * _sx]);
                }

                _x[i * _sx] = over_left(_lu[(i * _n) + i], s);
            }

            return;
        }

        // correction
        //   _fix = the correction of the solution _x + _tail (_x's entries
        // _sx apart) of A x = b (b's _sb apart): the residual b - A (x +
        // tail) of each of A's rows in the factors' order, each part by Dot2
        // rounded once (linalg_sums), solved in place by the factors.
        // *_largest is the correction's largest part in magnitude,
        // *_relative its largest relative to its part of x, at most 1 - 1
        // also where that part is 0: d_complex_matrix_solve's.
        static D_CONSTEXPR_CPP14 void
        correction(Type*              _fix,
                   magnitude*         _largest,
                   magnitude*         _relative,
                   const Type*        _x,
                   std::size_t        _sx,
                   const Type*        _tail,
                   const Type*        _a,
                   const Type*        _b,
                   std::size_t        _sb,
                   const Type*        _lu,
                   const std::size_t* _perm,
                   std::size_t        _n)
        {
            *_largest  = magnitude(0);
            *_relative = magnitude(0);

            // the residual, row by row in the factors' order
            for (std::size_t i = 0; i < _n; ++i)
            {
                _fix[i] = linalg_sums<Type>::dot2(_b[_perm[i] * _sb], true,
                                                  _a + (_perm[i] * _n), 1,
                                                  _x, _sx, _tail, true, _n);
            }

            substitute(_lu, _n, _fix, 1);

            // its sizes, part by part, whole and against x
            for (std::size_t i = 0; i < (2 * _n); ++i)
            {
                const Type&     f = _fix[i / 2];
                const Type&     v = _x[(i / 2) * _sx];
                const magnitude d = magnitude_of(((i % 2) == 0) ? f.real()
                                                                : f.imag());
                const magnitude x = magnitude_of(((i % 2) == 0) ? v.real()
                                                                : v.imag());
                const magnitude r = (d >= x) ? magnitude(1) : (d / x);

                if (d > *_largest)
                {
                    *_largest = d;
                }

                // a zero correction leaves its part as it is
                if ( (d != magnitude(0)) &&
                     (r > *_relative) )
                {
                    *_relative = r;
                }
            }

            return;
        }

        // refine
        //   _x, a column of the solution (n entries _sx apart) as the
        // factors gave it, refined as d_complex_matrix_solve refines: each
        // step's correction added to x and its tail, part by part, until every
        // part's correction lies below half its unit in the last place, or
        // neither the largest correction nor the largest relative halves
        // (the last not added), or D_CFG_MATH_MATRIX_REFINE_STEPS steps have
        // run; then x the pair's high parts, each its sum rounded once.
        static D_CONSTEXPR_CPP14 void
        refine(Type*              _x,
               std::size_t        _sx,
               Type*              _tail,
               Type*              _fix,
               const Type*        _a,
               const Type*        _b,
               std::size_t        _sb,
               const Type*        _lu,
               const std::size_t* _perm,
               std::size_t        _n)
        {
            magnitude last_largest  = magnitude(0);
            magnitude last_relative = magnitude(0);

            fill(_tail, _n, traits::zero());

            // each step: the correction, then whether it is worth adding
            for (std::size_t step = 0;
                 step <
                 static_cast<std::size_t>(D_CFG_MATH_MATRIX_REFINE_STEPS);
                 ++step)
            {
                magnitude largest  = magnitude(0);
                magnitude relative = magnitude(0);

                correction(_fix, &largest, &relative, _x, _sx, _tail, _a, _b,
                           _sb, _lu, _perm, _n);

                // no progress: neither the correction nor its relative size
                // halved
                if ( (step > 0)                                 &&
                     (largest > (last_largest / magnitude(2)))  &&
                     (relative > (last_relative / magnitude(2))) )
                {
                    break;
                }

                // the correction into the solution and its tail
                for (std::size_t i = 0; i < _n; ++i)
                {
                    linalg_sums<Type>::add_pair(&_x[i * _sx], &_tail[i],
                                                _fix[i]);
                }

                // converged: every part's correction below half its unit in
                // the last place
                if (relative <= (traits::epsilon() / magnitude(2)))
                {
                    break;
                }

                last_largest  = largest;
                last_relative = relative;
            }

            return;
        }

        // |_v|, of a part
        static D_CONSTEXPR_CPP14 magnitude
        magnitude_of(magnitude _v)
        {
            return (_v < magnitude(0)) ? -_v : _v;
        }

        static D_CONSTEXPR_CPP14 void
        submatrix(Type*       _out,
                  const Type* _a,
                  std::size_t _n,
                  std::size_t _row,
                  std::size_t _col)
        {
            std::size_t rr = 0;

            for (std::size_t r = 0; r < _n; ++r)
            {
                if (r != _row)
                {
                    std::size_t cc = 0;

                    for (std::size_t c = 0; c < _n; ++c)
                    {
                        if (c != _col)
                        {
                            _out[(rr * (_n - 1)) + cc] = _a[(r * _n) + c];
                            ++cc;
                        }
                    }

                    ++rr;
                }
            }
        }

        static D_CONSTEXPR_CPP14 Type
        cofactor(const Type* _a,
                 Type*       _scratch,
                 std::size_t _n,
                 std::size_t _row,
                 std::size_t _col)
        {
            const std::size_t m    = _n - 1;
            const Type        sign = (((_row + _col) % 2) == 0)
                                         ? traits::one()
                                         : -traits::one();

            submatrix(_scratch, _a, _n, _row, _col);

            return sign * determinant(_scratch, _scratch + (m * m), m);
        }

        static D_CONSTEXPR_CPP14 void
        cofactor_matrix(Type*       _out,
                        const Type* _a,
                        Type*       _scratch,
                        std::size_t _n,
                        bool        _adjugate)
        {
            for (std::size_t i = 0; i < _n; ++i)
            {
                for (std::size_t j = 0; j < _n; ++j)
                {
                    const Type c = cofactor(_a, _scratch, _n, i, j);

                    _out[_adjugate ? ((j * _n) + i) : ((i * _n) + j)] = c;
                }
            }
        }

        // ---- rotations, in transform.hpp's former expressions --------------

        static D_CONSTEXPR_CPP14 void
        rotation_2d(Type* _out, Type _c, Type _s)
        {
            _out[0] = _c;
            _out[1] = -_s;
            _out[2] = _s;
            _out[3] = _c;
        }

        static D_CONSTEXPR_CPP14 void
        rotation_3d(Type* _out, std::size_t _axis, Type _c, Type _s)
        {
            const std::size_t a = (_axis + 1) % 3;
            const std::size_t b = (_axis + 2) % 3;

            identity(_out, 3);

            _out[(a * 3) + a] = _c;
            _out[(a * 3) + b] = -_s;
            _out[(b * 3) + a] = _s;
            _out[(b * 3) + b] = _c;
        }

        static D_CONSTEXPR_CPP14 void
        rotation_axis(Type* _out, const Type* _k, Type _c, Type _s)
        {
            const Type t  = traits::one() - _c;
            const Type kx = _k[0];
            const Type ky = _k[1];
            const Type kz = _k[2];

            _out[0] = _c + kx * kx * t;
            _out[1] = kx * ky * t - kz * _s;
            _out[2] = kx * kz * t + ky * _s;
            _out[3] = ky * kx * t + kz * _s;
            _out[4] = _c + ky * ky * t;
            _out[5] = ky * kz * t - kx * _s;
            _out[6] = kz * kx * t - ky * _s;
            _out[7] = kz * ky * t + kx * _s;
            _out[8] = _c + kz * kz * t;
        }

        // ---- quaternions, in Type's own arithmetic -----------------------
        // As the C core defines each (S276), exact where Type is: the
        // product as the quaternion headers wrote it, the inverse q* / |q|^2
        // and the quotients by it, the rotation and its matrix over |q|^2,
        // so that any q not 0 names the rotation of q / |q|; Shepperd's
        // method, two vectors' quaternion and nlerp with their roots as norm
        // takes its own. The _fast forms are the former expressions. slerp,
        // exp, log, sqrt and pow go through double, by the C core's pure
        // bodies.

        static D_CONSTEXPR_CPP14 void
        quat_multiply(Type* _out, const Type* _a, const Type* _b)
        {
            const Type x = _a[3] * _b[0] + _a[0] * _b[3] + _a[1] * _b[2] -
                           _a[2] * _b[1];
            const Type y = _a[3] * _b[1] - _a[0] * _b[2] + _a[1] * _b[3] +
                           _a[2] * _b[0];
            const Type z = _a[3] * _b[2] + _a[0] * _b[1] - _a[1] * _b[0] +
                           _a[2] * _b[3];
            const Type w = _a[3] * _b[3] - _a[0] * _b[0] - _a[1] * _b[1] -
                           _a[2] * _b[2];

            _out[0] = x;
            _out[1] = y;
            _out[2] = z;
            _out[3] = w;
        }

        static D_CONSTEXPR_CPP14 void
        quat_multiply_fast(Type* _out, const Type* _a, const Type* _b)
        {
            quat_multiply(_out, _a, _b);
        }

        static D_CONSTEXPR_CPP14 void
        quat_conjugate(Type* _out, const Type* _q)
        {
            _out[0] = -_q[0];
            _out[1] = -_q[1];
            _out[2] = -_q[2];
            _out[3] = _q[3];
        }

        static D_CONSTEXPR_CPP14 void
        quat_inverse(Type* _out, const Type* _q)
        {
            const Type n = dot(_q, _q, 4);
            const Type x = -_q[0] / n;
            const Type y = -_q[1] / n;
            const Type z = -_q[2] / n;
            const Type w = _q[3] / n;

            _out[0] = x;
            _out[1] = y;
            _out[2] = z;
            _out[3] = w;
        }

        static D_CONSTEXPR_CPP14 void
        quat_divide(Type* _out, const Type* _a, const Type* _b)
        {
            Type inverse[4] = { Type(), Type(), Type(), Type() };

            quat_inverse(inverse, _b);
            quat_multiply(_out, _a, inverse);
        }

        static D_CONSTEXPR_CPP14 void
        quat_left_divide(Type* _out, const Type* _a, const Type* _b)
        {
            Type inverse[4] = { Type(), Type(), Type(), Type() };

            quat_inverse(inverse, _a);
            quat_multiply(_out, inverse, _b);
        }

        static D_CONSTEXPR_CPP14 Type
        quat_norm(const Type* _q)
        {
            return norm(_q, 4);
        }

        static D_CONSTEXPR_CPP14 void
        quat_normalize(Type* _out, const Type* _q)
        {
            const Type n = norm(_q, 4);

            for (std::size_t i = 0; i < 4; ++i)
            {
                _out[i] = (n == traits::zero()) ? _q[i] : (_q[i] / n);
            }
        }

        static D_CONSTEXPR_CPP14 void
        quat_normalize_fast(Type* _out, const Type* _q)
        {
            quat_normalize(_out, _q);
        }

        // ((w^2 - |u|^2) v + 2 (u . v) u + 2 w (u x v)) / |q|^2
        static D_CONSTEXPR_CPP14 void
        quat_rotate(Type* _out, const Type* _q, const Type* _v)
        {
            const Type two = traits::one() + traits::one();
            const Type uu  = dot(_q, _q, 3);
            const Type ww  = _q[3] * _q[3];
            const Type n   = uu + ww;
            const Type a   = ww - uu;
            const Type uv  = two * dot(_q, _v, 3);
            const Type tw  = two * _q[3];
            Type       c[3] = { Type(), Type(), Type() };
            Type       r[3] = { Type(), Type(), Type() };

            cross(c, _q, _v);

            for (std::size_t i = 0; i < 3; ++i)
            {
                r[i] = ((a * _v[i]) + (uv * _q[i]) + (tw * c[i])) / n;
            }

            for (std::size_t i = 0; i < 3; ++i)
            {
                _out[i] = r[i];
            }
        }

        static D_CONSTEXPR_CPP14 void
        quat_rotate_fast(Type* _out, const Type* _q, const Type* _v)
        {
            Type t[3]  = { Type(), Type(), Type() };
            Type ut[3] = { Type(), Type(), Type() };

            cross(t, _q, _v);
            scale(t, t, traits::one() + traits::one(), 3);
            cross(ut, _q, t);

            for (std::size_t i = 0; i < 3; ++i)
            {
                _out[i] = _v[i] + (t[i] * _q[3]) + ut[i];
            }
        }

        static D_CONSTEXPR_CPP14 void
        quat_to_matrix3(Type* _out, const Type* _q)
        {
            const Type x   = _q[0];
            const Type y   = _q[1];
            const Type z   = _q[2];
            const Type w   = _q[3];
            const Type two = traits::one() + traits::one();
            const Type xx  = x * x;
            const Type yy  = y * y;
            const Type zz  = z * z;
            const Type ww  = w * w;
            const Type n   = (xx + yy) + (zz + ww);

            _out[0] = ((ww + xx) - (yy + zz)) / n;
            _out[1] = (two * ((x * y) - (w * z))) / n;
            _out[2] = (two * ((x * z) + (w * y))) / n;
            _out[3] = (two * ((x * y) + (w * z))) / n;
            _out[4] = ((ww + yy) - (xx + zz)) / n;
            _out[5] = (two * ((y * z) - (w * x))) / n;
            _out[6] = (two * ((x * z) - (w * y))) / n;
            _out[7] = (two * ((y * z) + (w * x))) / n;
            _out[8] = ((ww + zz) - (xx + yy)) / n;
        }

        static D_CONSTEXPR_CPP14 void
        quat_to_matrix3_fast(Type* _out, const Type* _q)
        {
            const Type x   = _q[0];
            const Type y   = _q[1];
            const Type z   = _q[2];
            const Type w   = _q[3];
            const Type one = traits::one();
            const Type two = traits::one() + traits::one();

            _out[0] = one - (two * ((y * y) + (z * z)));
            _out[1] = two * ((x * y) - (w * z));
            _out[2] = two * ((x * z) + (w * y));
            _out[3] = two * ((x * y) + (w * z));
            _out[4] = one - (two * ((x * x) + (z * z)));
            _out[5] = two * ((y * z) - (w * x));
            _out[6] = two * ((x * z) - (w * y));
            _out[7] = two * ((y * z) + (w * x));
            _out[8] = one - (two * ((x * x) + (y * y)));
        }

        static D_CONSTEXPR_CPP14 void
        quat_to_matrix4(Type* _out, const Type* _q)
        {
            Type r[9] = { Type(), Type(), Type(), Type(), Type(),
                          Type(), Type(), Type(), Type() };

            quat_to_matrix3(r, _q);
            embed3(_out, r);
        }

        static D_CONSTEXPR_CPP14 void
        quat_to_matrix4_fast(Type* _out, const Type* _q)
        {
            Type r[9] = { Type(), Type(), Type(), Type(), Type(),
                          Type(), Type(), Type(), Type() };

            quat_to_matrix3_fast(r, _q);
            embed3(_out, r);
        }

        // Shepperd's method: the largest of 4w^2, 4x^2, 4y^2, 4z^2 (w first
        // among equals) gives its part, the rest over 4 times it; w >= 0
        static D_CONSTEXPR_CPP14 void
        quat_from_matrix3(Type* _out, const Type* _m)
        {
            const Type one  = traits::one();
            const Type two  = one + one;
            const Type c[4] = { ((one + _m[0]) - _m[4]) - _m[8],
                                ((one - _m[0]) + _m[4]) - _m[8],
                                ((one - _m[0]) - _m[4]) + _m[8],
                                ((one + _m[0]) + _m[4]) + _m[8] };
            std::size_t k   = 3;
            Type        q[4] = { Type(), Type(), Type(), Type() };

            for (std::size_t i = 0; i < 3; ++i)
            {
                if (c[i] > c[k])
                {
                    k = i;
                }
            }

            {
                const Type s   = traits::sqrt(c[k]);
                const Type den = two * s;

                q[k] = s / two;

                if (k == 0)
                {
                    q[1] = (_m[1] + _m[3]) / den;
                    q[2] = (_m[2] + _m[6]) / den;
                    q[3] = (_m[7] - _m[5]) / den;
                }
                else if (k == 1)
                {
                    q[0] = (_m[1] + _m[3]) / den;
                    q[2] = (_m[5] + _m[7]) / den;
                    q[3] = (_m[2] - _m[6]) / den;
                }
                else if (k == 2)
                {
                    q[0] = (_m[2] + _m[6]) / den;
                    q[1] = (_m[5] + _m[7]) / den;
                    q[3] = (_m[3] - _m[1]) / den;
                }
                else
                {
                    q[0] = (_m[7] - _m[5]) / den;
                    q[1] = (_m[2] - _m[6]) / den;
                    q[2] = (_m[3] - _m[1]) / den;
                }
            }

            // q or -q: the one with w >= 0
            if (q[3] < traits::zero())
            {
                negate(q, q, 4);
            }

            for (std::size_t i = 0; i < 4; ++i)
            {
                _out[i] = q[i];
            }
        }

        // (a x b, |a| |b| + a . b) normalized, the sum taken as |a x b|^2 /
        // (|a| |b| - a . b) where a . b < 0, so that it does not cancel;
        // exactly opposed, the half turn about a x e_k, e_k along a's
        // smallest part
        static D_CONSTEXPR_CPP14 void
        quat_from_two_vectors(Type* _out, const Type* _a, const Type* _b)
        {
            Type q[4] = { Type(), Type(), Type(), Type() };

            cross(q, _a, _b);

            // a zero vector names no direction: the identity
            if ( (dot(_a, _a, 3) == traits::zero()) ||
                 (dot(_b, _b, 3) == traits::zero()) )
            {
                _out[0] = traits::zero();
                _out[1] = traits::zero();
                _out[2] = traits::zero();
                _out[3] = traits::one();

                return;
            }

            {
                const Type d = dot(_a, _b, 3);
                const Type m = norm(_a, 3) * norm(_b, 3);

                // |a| |b| + a . b, a quotient where a . b < 0; 0 where the
                // two are exactly opposed, a x b 0
                if (d < traits::zero())
                {
                    const Type c = dot(q, q, 3);

                    q[3] = (c == traits::zero()) ? traits::zero()
                                                 : (c / (m - d));
                }
                else
                {
                    q[3] = m + d;
                }
            }

            // exactly opposed: an axis perpendicular to a
            if ( (q[0] == traits::zero())  &&
                 (q[1] == traits::zero())  &&
                 (q[2] == traits::zero())  &&
                 (q[3] == traits::zero()) )
            {
                const Type x = traits::abs(_a[0]);
                const Type y = traits::abs(_a[1]);
                const Type z = traits::abs(_a[2]);

                if ( (!(y < x)) &&
                     (!(z < x)) )
                {
                    q[1] = _a[2];
                    q[2] = -_a[1];
                }
                else if (!(z < y))
                {
                    q[0] = -_a[2];
                    q[2] = _a[0];
                }
                else
                {
                    q[0] = _a[1];
                    q[1] = -_a[0];
                }
            }

            quat_normalize(_out, q);
        }

        static D_CONSTEXPR_CPP14 void
        quat_nlerp(Type* _out, const Type* _a, const Type* _b, Type _t)
        {
            const Type rest  = traits::one() - _t;
            const bool flip  = (dot(_a, _b, 4) < traits::zero());
            Type       l[4]  = { Type(), Type(), Type(), Type() };

            for (std::size_t i = 0; i < 4; ++i)
            {
                const Type b = flip ? -_b[i] : _b[i];

                l[i] = (rest * _a[i]) + (_t * b);
            }

            quat_normalize(_out, l);
        }

        // through double, by the C core's pure bodies
        static D_CONSTEXPR_CPP14 void
        quat_slerp(Type* _out, const Type* _a, const Type* _b, Type _t)
        {
            double a[4] = { 0.0, 0.0, 0.0, 0.0 };
            double b[4] = { 0.0, 0.0, 0.0, 0.0 };
            double r[4] = { 0.0, 0.0, 0.0, 0.0 };

            to_doubles(a, _a, 4);
            to_doubles(b, _b, 4);
            d_internal_quaternion_slerp_pure(r, a, b, traits::to_double(_t));
            from_doubles(_out, r, 4);
        }

        static D_CONSTEXPR_CPP14 void
        quat_slerp_fast(Type* _out, const Type* _a, const Type* _b, Type _t)
        {
            quat_slerp(_out, _a, _b, _t);
        }

        static D_CONSTEXPR_CPP14 void
        quat_exp(Type* _out, const Type* _q)
        {
            double q[4] = { 0.0, 0.0, 0.0, 0.0 };
            double r[4] = { 0.0, 0.0, 0.0, 0.0 };

            to_doubles(q, _q, 4);
            d_internal_quaternion_exp_pure(r, q);
            from_doubles(_out, r, 4);
        }

        static D_CONSTEXPR_CPP14 void
        quat_log(Type* _out, const Type* _q)
        {
            double q[4] = { 0.0, 0.0, 0.0, 0.0 };
            double r[4] = { 0.0, 0.0, 0.0, 0.0 };

            to_doubles(q, _q, 4);
            d_internal_quaternion_log_pure(r, q);
            from_doubles(_out, r, 4);
        }

        static D_CONSTEXPR_CPP14 void
        quat_sqrt(Type* _out, const Type* _q)
        {
            double q[4] = { 0.0, 0.0, 0.0, 0.0 };
            double r[4] = { 0.0, 0.0, 0.0, 0.0 };

            to_doubles(q, _q, 4);
            d_internal_quaternion_sqrt_pure(r, q);
            from_doubles(_out, r, 4);
        }

        static D_CONSTEXPR_CPP14 void
        quat_pow(Type* _out, const Type* _q, Type _p)
        {
            double q[4] = { 0.0, 0.0, 0.0, 0.0 };
            double r[4] = { 0.0, 0.0, 0.0, 0.0 };

            to_doubles(q, _q, 4);
            d_internal_quaternion_pow_pure(r, q, traits::to_double(_p));
            from_doubles(_out, r, 4);
        }

        // the sine and cosine through double, as the angles are
        static D_CONSTEXPR_CPP20 void
        quat_from_axis_angle(Type* _out, const Type* _axis, Type _angle)
        {
            const Type length = norm(_axis, 3);

            // a zero axis names no rotation
            if (length == traits::zero())
            {
                _out[0] = traits::zero();
                _out[1] = traits::zero();
                _out[2] = traits::zero();
                _out[3] = traits::one();

                return;
            }

            const Type half = _angle / (traits::one() + traits::one());
            const Type s    = traits::from_double(roots::sin(
                                  traits::to_double(half))) / length;

            _out[0] = _axis[0] * s;
            _out[1] = _axis[1] * s;
            _out[2] = _axis[2] * s;
            _out[3] = traits::from_double(roots::cos(traits::to_double(half)));
        }

        static D_CONSTEXPR_CPP20 void
        quat_from_unit_axis_angle(Type*       _out,
                                  const Type* _axis,
                                  Type        _angle)
        {
            const Type half = _angle / (traits::one() + traits::one());
            const Type s    = traits::from_double(roots::sin(
                                  traits::to_double(half)));

            _out[0] = _axis[0] * s;
            _out[1] = _axis[1] * s;
            _out[2] = _axis[2] * s;
            _out[3] = traits::from_double(roots::cos(traits::to_double(half)));
        }

    private:
        // the 3 x 3 _r into the 4 x 4 identity's upper left
        static D_CONSTEXPR_CPP14 void
        embed3(Type* _out, const Type* _r)
        {
            identity(_out, 4);

            for (std::size_t i = 0; i < 3; ++i)
            {
                for (std::size_t j = 0; j < 3; ++j)
                {
                    _out[(i * 4) + j] = _r[(i * 3) + j];
                }
            }
        }

        // _n parts to and from double, by the traits
        static D_CONSTEXPR_CPP14 void
        to_doubles(double* _out, const Type* _v, std::size_t _n)
        {
            for (std::size_t i = 0; i < _n; ++i)
            {
                _out[i] = traits::to_double(_v[i]);
            }
        }

        static D_CONSTEXPR_CPP14 void
        from_doubles(Type* _out, const double* _v, std::size_t _n)
        {
            for (std::size_t i = 0; i < _n; ++i)
            {
                _out[i] = traits::from_double(_v[i]);
            }
        }

        // Bareiss's elimination: each entry below and right of the pivot its
        // 2-by-2 minor over the previous pivot, exact where Type is.
        static D_CONSTEXPR_CPP14 Type
        determinant_by(const Type*       _a,
                       Type*             _scratch,
                       std::size_t       _n,
                       linalg_method<0>)
        {
            Type prev = traits::one();
            Type sign = traits::one();

            for (std::size_t k = 0; k < (_n * _n); ++k)
            {
                _scratch[k] = _a[k];
            }

            for (std::size_t k = 0; k < _n; ++k)
            {
                // a zero pivot: swap in the first row below with a non-zero
                if (_scratch[(k * _n) + k] == traits::zero())
                {
                    std::size_t swap_row = k;

                    for (std::size_t r = k + 1; r < _n; ++r)
                    {
                        if (!(_scratch[(r * _n) + k] == traits::zero()))
                        {
                            swap_row = r;
                            break;
                        }
                    }

                    if (swap_row == k)
                    {
                        return traits::zero();
                    }

                    for (std::size_t c = 0; c < _n; ++c)
                    {
                        const Type t = _scratch[(k * _n) + c];

                        _scratch[(k * _n) + c]        =
                            _scratch[(swap_row * _n) + c];
                        _scratch[(swap_row * _n) + c] = t;
                    }

                    sign = -sign;
                }

                for (std::size_t i = k + 1; i < _n; ++i)
                {
                    for (std::size_t j = k + 1; j < _n; ++j)
                    {
                        _scratch[(i * _n) + j] =
                            ( (_scratch[(k * _n) + k] *
                               _scratch[(i * _n) + j]) -
                              (_scratch[(i * _n) + k] *
                               _scratch[(k * _n) + j]) ) / prev;
                    }
                }

                prev = _scratch[(k * _n) + k];
            }

            return sign * prev;
        }

        // LU with partial pivoting, as complex_matrix.h's d_complex_matrix_lu
        // and d_complex_matrix_lu_det:
        // each column's pivot its entry of largest magnitude at or below the
        // diagonal, the first among equals; each row below less its
        // multiplier, the entry over the pivot, times the pivot row; 0 where
        // a column has no pivot, and else the sign of the row swaps times
        // the diagonal's entries, in order - the sign 1 or 0 - 1, as the
        // product's first factor.
        static D_CONSTEXPR_CPP14 Type
        determinant_by(const Type*       _a,
                       Type*             _scratch,
                       std::size_t       _n,
                       linalg_method<1>)
        {
            bool singular = false;
            bool negative = false;

            // A, to be factored in place
            for (std::size_t k = 0; k < (_n * _n); ++k)
            {
                _scratch[k] = _a[k];
            }

            // each column in turn: its pivot, then the rows below it
            for (std::size_t col = 0; col < _n; ++col)
            {
                const std::size_t pivot = pivot_of(_scratch, _n, _n, col);

                // a zero column: singular, and nothing to eliminate
                if (_scratch[(pivot * _n) + col] == traits::zero())
                {
                    singular = true;

                    continue;
                }

                // the pivot row up, the sign turned
                if (pivot != col)
                {
                    swap_rows(_scratch, _n, col, pivot);
                    negative = !negative;
                }

                const Type p = _scratch[(col * _n) + col];

                // the rows below less their multiples of it
                for (std::size_t r = col + 1; r < _n; ++r)
                {
                    const Type f = over_right(_scratch[(r * _n) + col], p);

                    _scratch[(r * _n) + col] = f;

                    for (std::size_t c = col + 1; c < _n; ++c)
                    {
                        _scratch[(r * _n) + c] =
                            _scratch[(r * _n) + c] -
                            (f * _scratch[(col * _n) + c]);
                    }
                }
            }

            // a column with no pivot: 0
            if (singular)
            {
                return traits::zero();
            }

            Type d = negative ? (traits::zero() - traits::one())
                              : traits::one();

            // the sign times the diagonal, in order
            for (std::size_t i = 0; i < _n; ++i)
            {
                d = d * _scratch[(i * _n) + i];
            }

            return d;
        }

        // the row of the first entry of largest magnitude in column _col, at
        // or below the diagonal, of the _rows-by-_cols _a.
        static D_CONSTEXPR_CPP14 std::size_t
        pivot_of(const Type* _a,
                 std::size_t _rows,
                 std::size_t _cols,
                 std::size_t _col)
        {
            std::size_t pivot = _col;
            magnitude   maxv  = traits::magnitude(_a[(_col * _cols) + _col]);

            for (std::size_t r = _col + 1; r < _rows; ++r)
            {
                const magnitude v = traits::magnitude(_a[(r * _cols) + _col]);

                if (v > maxv)
                {
                    maxv  = v;
                    pivot = r;
                }
            }

            return pivot;
        }

        // rows _i and _j of the _cols-wide _a, swapped.
        static D_CONSTEXPR_CPP14 void
        swap_rows(Type*       _a,
                  std::size_t _cols,
                  std::size_t _i,
                  std::size_t _j)
        {
            for (std::size_t c = 0; c < _cols; ++c)
            {
                const Type t = _a[(_i * _cols) + c];

                _a[(_i * _cols) + c] = _a[(_j * _cols) + c];
                _a[(_j * _cols) + c] = t;
            }
        }

        // _d^-1 _x: _x over _d where products commute, one rounding; else
        // 1 / _d, then times _x on the left.
        static D_CONSTEXPR_CPP14 Type
        over_left(const Type& _d, const Type& _x)
        {
            return traits::is_commutative ? (_x / _d)
                                          : ((traits::one() / _d) * _x);
        }

        // _x _d^-1: _x over _d where products commute; else _x times 1 / _d
        // on the right.
        static D_CONSTEXPR_CPP14 Type
        over_right(const Type& _x, const Type& _d)
        {
            return traits::is_commutative ? (_x / _d)
                                          : (_x * (traits::one() / _d));
        }
    };

NS_END  // internal

// 2.5    Scalar helpers, and the headers not yet on the C core
//------------------------------------------------------------------------------
// transform, decomposition, eigen, svd and dynamic_matrix still call these.
// sqrt_c and acos_c are the C core's now - correctly rounded, and within an
// ulp - rather than a hundred Newton steps and a
// 6.7e-5 polynomial; cos_c and sin_c keep their series, reduced without
// `long long`, which ISO strict C++98 has not. They go when those headers
// move to the C core.
NS_INTERNAL

    // abs_c
    //   function: absolute value of a scalar.
    template<typename Type>
    inline D_CONSTEXPR Type
    abs_c(Type _x) D_NOEXCEPT
    {
        return (_x < static_cast<Type>(0)) ? -_x : _x;
    }

    // sqrt_c
    //   function: the correctly rounded square root, as a constant expression
    // from C++14 (non-positive input -> 0, as before).
    inline D_CONSTEXPR_CPP14 double
    sqrt_c(double _x) D_NOEXCEPT
    {
        return (_x <= 0.0) ? 0.0 : d_internal_math_sqrt_pure(_x);
    }

    // acos_c
    //   function: arc-cosine over [-1, 1], in radians, within an ulp; an
    // input outside the domain is clamped into it, as before.
    inline D_CONSTEXPR_CPP14 double
    acos_c(double _x) D_NOEXCEPT
    {
        return d_internal_math_acos_pure( (_x < -1.0) ? -1.0 :
                                (_x >  1.0) ?  1.0 : _x );
    }

    // cos_c
    //   function: cosine, via range reduction to [-pi, pi] and a Taylor
    // series. Accurate to roughly 1e-13 across the reduced range.
    inline D_CONSTEXPR_CPP14 double
    cos_c(double _x) D_NOEXCEPT
    {
        const double pi     = 3.14159265358979323846;
        const double two_pi = 6.28318530717958647692;
        // the nearest whole number of turns: 1.5 * 2^52 rounds a double of
        // smaller magnitude to an integer, in pure arithmetic
        const double turns  = _x / two_pi;
        const double magic  = 6755399441055744.0;
        const double k      = (turns < 4503599627370496.0 &&
                               turns > -4503599627370496.0)
                                  ? ((turns + magic) - magic)
                                  : 0.0;
        double       r      = _x - (k * two_pi);

        // into [-pi, pi]
        if (r > pi)
        {
            r -= two_pi;
        }

        if (r < -pi)
        {
            r += two_pi;
        }

        // Taylor series: sum_{n>=0} (-1)^n r^(2n) / (2n)!.
        const double r2   = r * r;
        double       term = 1.0;
        double       sum  = 1.0;

        for (int n = 1; n < 16; ++n)
        {
            term = -term * r2 /
                   static_cast<double>(((2 * n) - 1) * (2 * n));
            sum  = sum + term;
        }

        return sum;
    }

    // sin_c
    //   function: sine, expressed as cos(x - pi/2).
    inline D_CONSTEXPR_CPP14 double
    sin_c(double _x) D_NOEXCEPT
    {
        const double half_pi = 1.57079632679489661923;

        return cos_c(_x - half_pi);
    }

    // linalg_component
    //   trait: 1 where a vector's component given as an A converts to Type
    // as one: an arithmetic type, or Type itself, so a number type's own
    // values are components too. Constrains the component constructors so
    // they never shadow copy or array construction.
    template<typename A,
             typename Type>
    struct linalg_component
    {
        enum
        {
            value = ( (re_std::is_arithmetic<A>::value) ||
                      (re_std::is_same<A, Type>::value) ) ? 1 : 0
        };
    };

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    // all_components
    //   trait: true when every type in the pack is a component of a vector
    // of Type, as linalg_component says (C++11).
    template<typename    Type,
             typename... Args>
    struct all_components : re_std::integral_constant<bool, true>
    {};

    template<typename    Type,
             typename    Head,
             typename... Tail>
    struct all_components<Type, Head, Tail...>
        : re_std::integral_constant<bool,
              ( (linalg_component<typename re_std::decay<Head>::type,
                                  Type>::value != 0) &&
                all_components<Type, Tail...>::value )>
    {};

    // all_arithmetic
    //   trait: true when every type in the pack is an arithmetic type. Used to
    // constrain the variadic component constructors (C++11) so they never
    // shadow copy or array construction.
    template<typename...>
    struct all_arithmetic : re_std::integral_constant<bool, true>
    {};

    template<typename    Head,
             typename... Tail>
    struct all_arithmetic<Head, Tail...>
        : re_std::integral_constant<bool,
              ( re_std::is_arithmetic<
                    typename re_std::decay<Head>::type>::value &&
                all_arithmetic<Tail...>::value )>
    {};
#endif

NS_END  // internal


//==============================================================================
// 3.  DEFAULT TOLERANCE
//==============================================================================

// default_tolerance
//   function: the relative tolerance the iterative kernels - the
// symmetric eigensolver, power iteration, the SVD - take when the caller
// supplies none, and that is_invertible and is_singular compare a
// determinant with: as a double, four of double's epsilons, or as
// default_tolerance<Type>() in another type, Type's number_traits'
// tolerance, four of its epsilons and 0 for an exact type (S157). (The
// default template argument it once had is C++11's; the double overload
// serves every level.) The comparisons given no tolerance - equals,
// approx_equal, is_symmetric, is_identity, is_unit, is_orthogonal - take
// internal::linalg_tolerance's, scaled by their operands.
inline D_CONSTEXPR double
default_tolerance() D_NOEXCEPT
{
    return 4.0 * DBL_EPSILON;
}

template<typename Type>
inline D_CONSTEXPR Type
default_tolerance() D_NOEXCEPT
{
    return number_traits<Type>::tolerance();
}

NS_INTERNAL

    // linalg_tolerance
    //   function: the tolerance a comparison of the _n entries of _a with
    // _b's takes when given none (S157, S158): the type's own tolerance for
    // a pair, number_traits<Type>::tolerance(x, y), of x, the entry of the
    // largest magnitude - among them 1 where _with_one is set, for a
    // comparison with the identity or with a unit's norm - and y, the entry
    // that carries the largest epsilon: for a floating-point type four of
    // its epsilons times the largest magnitude, for a value 0 where every
    // entry is exact and else four of the largest epsilon times the largest
    // magnitude - relative to the operands' scale, as Julia's isapprox and
    // Eigen's isApprox are, with a few epsilons rather than their looser
    // defaults - and for a type that specializes the traits, what its
    // author says.
    template<typename Type>
    D_CONSTEXPR_CPP14 typename number_traits<Type>::magnitude_type
    linalg_tolerance(const Type* _a,
                     const Type* _b,
                     std::size_t _n,
                     bool        _with_one)
    {
        typedef number_traits<Type>                 traits;
        typedef typename traits::magnitude_type     magnitude;

        Type      big   = _with_one ? traits::one() : traits::zero();
        Type      loose = traits::zero();
        magnitude scale = traits::magnitude(big);
        magnitude eps   = traits::epsilon(loose);

        for (std::size_t k = 0; k < (2 * _n); ++k)
        {
            const Type&     x = (k < _n) ? _a[k] : _b[k - _n];
            const magnitude m = traits::magnitude(x);
            const magnitude e = traits::epsilon(x);

            // the largest magnitude, and the largest epsilon, the first
            if (scale < m)
            {
                scale = m;
                big   = x;
            }

            if (eps < e)
            {
                eps   = e;
                loose = x;
            }
        }

        return traits::tolerance(big, loose);
    }

NS_END  // internal


//==============================================================================
// 4.  STRUCTURAL TRAITS
//==============================================================================

// is_vector
//   trait: detects a linalg::vector instantiation.
template<typename Type>
struct is_vector : re_std::integral_constant<bool, false>
{};

template<typename    Type,
         std::size_t N>
struct is_vector<vector<Type, N> > : re_std::integral_constant<bool, true>
{};

// is_matrix
//   trait: detects a linalg::matrix instantiation.
template<typename Type>
struct is_matrix : re_std::integral_constant<bool, false>
{};

template<typename    Type,
         std::size_t Rows,
         std::size_t Cols>
struct is_matrix<matrix<Type, Rows, Cols> >
    : re_std::integral_constant<bool, true>
{};

// is_square_matrix
//   trait: detects a square matrix (rows == cols).
template<typename Type>
struct is_square_matrix : re_std::integral_constant<bool, false>
{};

template<typename    Type,
         std::size_t N>
struct is_square_matrix<matrix<Type, N, N> >
    : re_std::integral_constant<bool, true>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
// is_vector_v / is_matrix_v / is_square_matrix_v
//   variable template: the traits' values (C++14).
template<typename Type>
D_INLINE_VAR D_CONSTEXPR_VAR bool is_vector_v = is_vector<Type>::value;

template<typename Type>
D_INLINE_VAR D_CONSTEXPR_VAR bool is_matrix_v = is_matrix<Type>::value;

template<typename Type>
D_INLINE_VAR D_CONSTEXPR_VAR bool is_square_matrix_v =
    is_square_matrix<Type>::value;
#endif  // D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES

#if D_ENV_CPP_FEATURE_LANG_CONCEPTS
// vector_c / matrix_c / square_matrix_c
//   concept: the traits as constraints (C++20).
template<typename Type>
concept vector_c = is_vector<Type>::value;

template<typename Type>
concept matrix_c = is_matrix<Type>::value;

template<typename Type>
concept square_matrix_c = is_square_matrix<Type>::value;
#endif  // D_ENV_CPP_FEATURE_LANG_CONCEPTS

}  // linalg
NS_END  // math
NS_END  // djinterp


#endif  // DJINTERP_MATH_LINEAR_ALGEBRA_LINALG_COMMON_HPP
