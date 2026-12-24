/*******************************************************************************
* djinterp [math]                                                     square.hpp
*
* Square-matrix operations for the linear-algebra subframework.
*   Free function templates over matrix<Type, N, N>: the determinant, the
* inverse, invertibility tests, the submatrix / matrix_minor / cofactor family,
* the adjugate, and an orthogonality test. A face over the C core: for float,
* double and long double each routine is one of c/math/matrix.h's kernels on
* the matrix's own array, with its scratch on the stack; for any other
* element type the generic path (linalg_common.hpp) runs the same
* algorithms in the type's arithmetic. Everything compiles from C++98, and
* every routine is a constant expression from C++14.
*
* PROVIDED FUNCTIONS:
*   determinant(m) / det(m)         - determinant (fraction-free elimination)
*   is_invertible(m [, tol])        - nonzero-determinant test
*   is_singular(m [, tol])          - complement of is_invertible
*   inverse(m) / inv(m)             - inverse (Gauss-Jordan, partial pivoting)
*   submatrix(m, i, j)              - (N-1)x(N-1) block, row i and col j gone
*   matrix_minor(m, i, j)           - determinant of that block
*   cofactor(m, i, j)               - signed minor (-1)^(i+j) * minor
*   cofactor_matrix(m)              - matrix of cofactors
*   adjugate(m)                     - transpose of the cofactor matrix
*   is_orthogonal(m [, tol])        - test M^T M == I
*   is_unitary(m [, tol])           - test M^H M == I, of a matrix of
*                                     math::complex<T>; of a real one,
*                                     is_orthogonal (S354)
*
* DESIGN NOTES:
*   - determinant uses the Bareiss fraction-free algorithm: a single code path
*     that is EXACT for integral element types (every intermediate division is
*     exact) and correct for floating-point types. As a consequence the whole
*     minor/cofactor/adjugate family is integer-exact, and the identity
*     A * adjugate(A) == determinant(A) * I holds exactly for integral matrices.
*     For floating-point matrices the algorithm pivots only to avoid a zero
*     leading entry; it is well suited to the small fixed dimensions this
*     library targets.
*   - inverse requires a floating-point element type (an integer matrix has no
*     integer inverse in general) and returns the zero matrix for a singular
*     input - pair it with is_invertible to guard. It pivots on the
*     largest-magnitude entry for numerical stability; in floating point a
*     singular matrix's last pivot can round to a tiny non-zero, so a
*     near-singular result is the caller's to recognize, as it always was.
*   - submatrix / matrix_minor / cofactor / cofactor_matrix / adjugate require
*     N >= 2. matrix_minor is not called minor, which <sys/types.h> or
*     <sys/sysmacros.h> defines as a macro.
*   - These are free functions (mirroring the geometry measure headers) but
*     compose directly with the core fluent members, e.g.
*       inverse(a).transposed()        determinant(a.transposed())
*
* HOW TO USE
* ----------
*   Include it, or linalg.hpp. determinant, inverse, matrix_minor, cofactor,
* adjugate and the invertibility and orthogonality tests take a square matrix.
*
* OPTIONS
* -------
*   The tests take a tolerance, default_tolerance<T>() by default.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. It compiles at every level from ISO
* strict C++98.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/modules/math/cpp/linear_algebra/square.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.22
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DETERMINANT AND INVERSE
    -----------------------
2.  MINORS AND COFACTORS
    --------------------
3.  ORTHOGONALITY
    -------------
*/

#ifndef DJINTERP_MATH_LINEAR_ALGEBRA_SQUARE_HPP
#define DJINTERP_MATH_LINEAR_ALGEBRA_SQUARE_HPP 1

// std
#include <cstddef>                 // std::size_t
// djinterp
#include "../../../../cpp/djinterp.hpp" // framework root
#include "./linalg_common.hpp"     // internal::linalg_kernel
#include "../number_traits.hpp"    // number_traits
#include "./matrix.hpp"            // matrix
#include "./vector.hpp"            // vector


NS_DJINTERP
NS_MATH
namespace linalg
{


//==============================================================================
// 1.  DETERMINANT AND INVERSE
//==============================================================================

// determinant
//   function: det(_m), by Bareiss's fraction-free elimination.
template<typename    Type,
         std::size_t N>
D_CONSTEXPR_CPP14 Type
determinant(const matrix<Type, N, N>& _m) D_NOEXCEPT
{
    Type scratch[N * N] = { Type() };

    return internal::linalg_kernel<Type>::determinant(_m.data(), scratch, N);
}

// det
//   function: short alias for determinant.
template<typename    Type,
         std::size_t N>
D_CONSTEXPR_CPP14 Type
det(const matrix<Type, N, N>& _m) D_NOEXCEPT
{
    return determinant(_m);
}

// is_invertible
//   function: true when det(_m)'s magnitude exceeds _tol: |det(_m)| for a
// real type, |re| + |im| for a complex one (number_traits); _tol given
// none, the type's tolerance, as default_tolerance gives it.
template<typename    Type,
         std::size_t N>
D_CONSTEXPR_CPP14 bool
is_invertible(
    const matrix<Type, N, N>&                    _m,
    typename number_traits<Type>::magnitude_type _tol =
        number_traits<Type>::tolerance()
) D_NOEXCEPT
{
    return (number_traits<Type>::magnitude(determinant(_m)) > _tol);
}

// is_singular
//   function: complement of is_invertible.
template<typename    Type,
         std::size_t N>
D_CONSTEXPR_CPP14 bool
is_singular(
    const matrix<Type, N, N>&                    _m,
    typename number_traits<Type>::magnitude_type _tol =
        number_traits<Type>::tolerance()
) D_NOEXCEPT
{
    return !is_invertible(_m, _tol);
}

// inverse
//   function: _m^-1 by Gauss-Jordan with partial pivoting; the zero matrix
// when no pivot can be found. Any element type but an integer type, which
// number_traits marks: a floating-point type, or one whose quotients are
// exact, as a math::value's are, whose inverse is then exact.
template<typename    Type,
         std::size_t N>
D_CONSTEXPR_CPP14 matrix<Type, N, N>
inverse(const matrix<Type, N, N>& _m) D_NOEXCEPT
{
    D_STATIC_ASSERT((!number_traits<Type>::is_integer),
                    "inverse: an integer element type has no integer "
                    "inverse in general.");

    matrix<Type, N, N> result;
    Type               scratch[N * N] = { Type() };

    (void)internal::linalg_kernel<Type>::inverse(&result(0, 0),
                                                 scratch,
                                                 _m.data(),
                                                 N);

    return result;
}

// inv
//   function: short alias for inverse.
template<typename    Type,
         std::size_t N>
D_CONSTEXPR_CPP14 matrix<Type, N, N>
inv(const matrix<Type, N, N>& _m) D_NOEXCEPT
{
    return inverse(_m);
}


//==============================================================================
// 2.  MINORS AND COFACTORS
//==============================================================================
// Each needs N >= 2; the minors are determinants, so integer-exact.

// submatrix
//   function: the (N-1)x(N-1) block with row _row and column _col removed.
template<typename    Type,
         std::size_t N>
D_CONSTEXPR_CPP14 matrix<Type, N - 1, N - 1>
submatrix(
    const matrix<Type, N, N>& _m,
    std::size_t               _row,
    std::size_t               _col
) D_NOEXCEPT
{
    D_STATIC_ASSERT((N >= 2), "submatrix: requires dimension >= 2.");

    matrix<Type, N - 1, N - 1> s;

    internal::linalg_kernel<Type>::submatrix(&s(0, 0),
                                             _m.data(),
                                             N,
                                             _row,
                                             _col);

    return s;
}

// matrix_minor
//   function: the determinant of submatrix(_m, _row, _col).
template<typename    Type,
         std::size_t N>
D_CONSTEXPR_CPP14 Type
matrix_minor(
    const matrix<Type, N, N>& _m,
    std::size_t               _row,
    std::size_t               _col
) D_NOEXCEPT
{
    D_STATIC_ASSERT((N >= 2), "matrix_minor: requires dimension >= 2.");

    return determinant(submatrix(_m, _row, _col));
}

// cofactor
//   function: (-1)^(_row + _col) * matrix_minor(_m, _row, _col).
template<typename    Type,
         std::size_t N>
D_CONSTEXPR_CPP14 Type
cofactor(
    const matrix<Type, N, N>& _m,
    std::size_t               _row,
    std::size_t               _col
) D_NOEXCEPT
{
    D_STATIC_ASSERT((N >= 2), "cofactor: requires dimension >= 2.");

    Type scratch[2 * N * N] = { Type() };

    return internal::linalg_kernel<Type>::cofactor(_m.data(),
                                                   scratch,
                                                   N,
                                                   _row,
                                                   _col);
}

// cofactor_matrix
//   function: the matrix whose (i, j) entry is cofactor(_m, i, j).
template<typename    Type,
         std::size_t N>
D_CONSTEXPR_CPP14 matrix<Type, N, N>
cofactor_matrix(const matrix<Type, N, N>& _m) D_NOEXCEPT
{
    D_STATIC_ASSERT((N >= 2), "cofactor_matrix: requires dimension >= 2.");

    matrix<Type, N, N> c;
    Type               scratch[2 * N * N] = { Type() };

    internal::linalg_kernel<Type>::cofactor_matrix(&c(0, 0),
                                                   _m.data(),
                                                   scratch,
                                                   N,
                                                   false);

    return c;
}

// adjugate
//   function: the transpose of the cofactor matrix; A * adj(A) = det(A) * I.
template<typename    Type,
         std::size_t N>
D_CONSTEXPR_CPP14 matrix<Type, N, N>
adjugate(const matrix<Type, N, N>& _m) D_NOEXCEPT
{
    D_STATIC_ASSERT((N >= 2), "adjugate: requires dimension >= 2.");

    matrix<Type, N, N> a;
    Type               scratch[2 * N * N] = { Type() };

    internal::linalg_kernel<Type>::cofactor_matrix(&a(0, 0),
                                                   _m.data(),
                                                   scratch,
                                                   N,
                                                   true);

    return a;
}


//==============================================================================
// 3.  ORTHOGONALITY
//==============================================================================

// is_orthogonal
//   function: true when _m^T * _m equals the identity within _tol; given
// none, within is_identity's own (S157).
template<typename    Type,
         std::size_t N>
D_CONSTEXPR_CPP14 bool
is_orthogonal(
    const matrix<Type, N, N>& _m
) D_NOEXCEPT
{
    return _m.transposed().times(_m).is_identity();
}

template<typename    Type,
         std::size_t N>
D_CONSTEXPR_CPP14 bool
is_orthogonal(
    const matrix<Type, N, N>&                    _m,
    typename number_traits<Type>::magnitude_type _tol
) D_NOEXCEPT
{
    return _m.transposed().times(_m).is_identity(_tol);
}

// is_unitary
//   function: true when _m^H * _m, its conjugate transpose times it,
// equals the identity within _tol, given none within is_identity's own
// (S157); of a real matrix is_orthogonal (S322, S354).
template<typename    Type,
         std::size_t N>
D_CONSTEXPR_CPP14 bool
is_unitary(
    const matrix<Type, N, N>& _m
) D_NOEXCEPT
{
    return is_orthogonal(_m);
}

template<typename    Type,
         std::size_t N>
D_CONSTEXPR_CPP14 bool
is_unitary(
    const matrix<Type, N, N>&                    _m,
    typename number_traits<Type>::magnitude_type _tol
) D_NOEXCEPT
{
    return is_orthogonal(_m,
                         _tol);
}

NS_INTERNAL

    // linalg_adjoint_times
    //   function: _m^H * _m, each entry the sum from 0, in order, of
    // conj(m_ki) m_kj.
    template<typename    Type,
             std::size_t N>
    D_CONSTEXPR_CPP14 matrix<complex<Type>, N, N>
    linalg_adjoint_times(
        const matrix<complex<Type>, N, N>& _m
    ) D_NOEXCEPT
    {
        matrix<complex<Type>, N, N> out;

        // each entry, row i of m^H by column j of m
        for (std::size_t i = 0; i < N; ++i)
        {
            for (std::size_t j = 0; j < N; ++j)
            {
                complex<Type> sum;

                for (std::size_t k = 0; k < N; ++k)
                {
                    sum += (conj(_m(k, i)) * _m(k, j));
                }

                out(i, j) = sum;
            }
        }

        return out;
    }

NS_END  // internal

template<typename    Type,
         std::size_t N>
D_CONSTEXPR_CPP14 bool
is_unitary(
    const matrix<complex<Type>, N, N>& _m
) D_NOEXCEPT
{
    return internal::linalg_adjoint_times(_m).is_identity();
}

template<typename    Type,
         std::size_t N>
D_CONSTEXPR_CPP14 bool
is_unitary(
    const matrix<complex<Type>, N, N>& _m,
    Type                               _tol
) D_NOEXCEPT
{
    return internal::linalg_adjoint_times(_m).is_identity(_tol);
}

}  // linalg
NS_END  // math
NS_END  // djinterp


#endif  // DJINTERP_MATH_LINEAR_ALGEBRA_SQUARE_HPP
